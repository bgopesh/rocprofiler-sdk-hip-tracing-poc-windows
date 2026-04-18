#include "mock_sdk_tracer.h"

#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <mutex>
#include <vector>

//=============================================================================
// Forward declaration of HIP dispatch table (from mock-hip-runtime)
//=============================================================================

struct dim3
{
    uint32_t x, y, z;
};

enum hipError_t
{
    hipSuccess = 0
};

enum hipMemcpyKind
{
    hipMemcpyHostToHost     = 0,
    hipMemcpyHostToDevice   = 1,
    hipMemcpyDeviceToHost   = 2,
    hipMemcpyDeviceToDevice = 3,
    hipMemcpyDefault        = 4
};

struct HipDispatchTable
{
    uint64_t   size;
    hipError_t (*hipMalloc)(void** ptr, size_t size);
    hipError_t (*hipFree)(void* ptr);
    hipError_t (*hipMemcpy)(void* dst, const void* src, size_t count, hipMemcpyKind kind);
    hipError_t (*hipStreamCreate)(void** stream);
    hipError_t (*hipStreamDestroy)(void* stream);
    hipError_t (*hipLaunchKernel)(const void* func,
                                  dim3        gridDim,
                                  dim3        blockDim,
                                  void**      args,
                                  size_t      sharedMem,
                                  void*       stream);
    hipError_t (*hipDeviceSynchronize)();
};

//=============================================================================
// Global tracing state
//=============================================================================

namespace
{
// Trace buffer storage (simplified - rocprofiler-sdk uses double-buffering)
std::vector<hip_api_ext_record_t> g_trace_buffer;
std::mutex                        g_trace_mutex;

// Correlation ID counter (atomic for thread safety)
std::atomic<uint64_t> g_correlation_id_counter{1};

// Original table pointers (saved from rocprofiler_set_api_table)
HipDispatchTable  g_original_table   = {};
HipDispatchTable* g_profiler_table   = nullptr;

//=============================================================================
// Timestamp function (Windows equivalent of rocprofiler-sdk's timestamp_ns)
// Uses QueryPerformanceCounter instead of clock_gettime(CLOCK_BOOTTIME)
//=============================================================================

uint64_t
get_timestamp_ns()
{
    static LARGE_INTEGER frequency = {0};
    if(frequency.QuadPart == 0)
    {
        QueryPerformanceFrequency(&frequency);
    }

    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);

    // Convert to nanoseconds: (counter * 1e9) / frequency
    return static_cast<uint64_t>((counter.QuadPart * 1000000000ULL) / frequency.QuadPart);
}

//=============================================================================
// API name lookup table
//=============================================================================

const char*
get_api_name(uint32_t operation_id)
{
    static const char* names[] = {"hipMalloc",
                                  "hipFree",
                                  "hipMemcpy",
                                  "hipStreamCreate",
                                  "hipStreamDestroy",
                                  "hipLaunchKernel",
                                  "hipDeviceSynchronize"};

    return (operation_id < HIPAPI_COUNT) ? names[operation_id] : "Unknown";
}

//=============================================================================
// Wrapper functions (modeled after rocprofiler-sdk/hip.cpp:187-337)
//=============================================================================

// Generic wrapper template for any HIP API function
// This is the core pattern from rocprofiler-sdk
template<typename RetT, typename... Args>
RetT
generic_hip_wrapper(RetT (*original_func)(Args...),
                    const char* api_name,
                    uint32_t    operation_id,
                    Args... args)
{
    // Phase 1: Allocate record and set metadata
    hip_api_ext_record_t record = {};
    record.size                 = sizeof(record);
    record.kind                 = 0;  // HIP_RUNTIME_API
    record.operation            = operation_id;
    record.correlation_id_internal = g_correlation_id_counter.fetch_add(1);
    record.thread_id               = GetCurrentThreadId();

    // Phase 2: Capture start timestamp (close to actual call)
    record.start_timestamp = get_timestamp_ns();

    // Phase 3: Execute original function
    RetT result = original_func(args...);

    // Phase 4: Capture end timestamp (close to return)
    record.end_timestamp = get_timestamp_ns();

    // Phase 5: Store return value
    record.return_value = (result == hipSuccess) ? 0 : static_cast<int>(result);

    // Phase 6: Emplace record into buffer (thread-safe)
    {
        std::lock_guard<std::mutex> lock(g_trace_mutex);
        g_trace_buffer.push_back(record);
    }

    printf("  [TRACER] Traced %s: corr_id=%llu, duration=%llu ns\n",
           api_name,
           record.correlation_id_internal,
           record.end_timestamp - record.start_timestamp);

    return result;
}

//=============================================================================
// Specific wrapper functions (called by modified dispatch table)
//=============================================================================

hipError_t
wrapped_hipMalloc(void** ptr, size_t size)
{
    printf("  [TRACER] ENTER hipMalloc\n");
    auto result = generic_hip_wrapper(g_original_table.hipMalloc,
                                     "hipMalloc",
                                     HIPAPI_hipMalloc,
                                     ptr,
                                     size);
    printf("  [TRACER] EXIT hipMalloc\n");
    return result;
}

hipError_t
wrapped_hipFree(void* ptr)
{
    printf("  [TRACER] ENTER hipFree\n");
    auto result =
        generic_hip_wrapper(g_original_table.hipFree, "hipFree", HIPAPI_hipFree, ptr);
    printf("  [TRACER] EXIT hipFree\n");
    return result;
}

hipError_t
wrapped_hipMemcpy(void* dst, const void* src, size_t count, hipMemcpyKind kind)
{
    printf("  [TRACER] ENTER hipMemcpy\n");
    auto result = generic_hip_wrapper(g_original_table.hipMemcpy,
                                     "hipMemcpy",
                                     HIPAPI_hipMemcpy,
                                     dst,
                                     src,
                                     count,
                                     kind);
    printf("  [TRACER] EXIT hipMemcpy\n");
    return result;
}

hipError_t
wrapped_hipStreamCreate(void** stream)
{
    printf("  [TRACER] ENTER hipStreamCreate\n");
    auto result = generic_hip_wrapper(g_original_table.hipStreamCreate,
                                     "hipStreamCreate",
                                     HIPAPI_hipStreamCreate,
                                     stream);
    printf("  [TRACER] EXIT hipStreamCreate\n");
    return result;
}

hipError_t
wrapped_hipStreamDestroy(void* stream)
{
    printf("  [TRACER] ENTER hipStreamDestroy\n");
    auto result = generic_hip_wrapper(g_original_table.hipStreamDestroy,
                                     "hipStreamDestroy",
                                     HIPAPI_hipStreamDestroy,
                                     stream);
    printf("  [TRACER] EXIT hipStreamDestroy\n");
    return result;
}

hipError_t
wrapped_hipLaunchKernel(const void* func,
                        dim3        gridDim,
                        dim3        blockDim,
                        void**      args,
                        size_t      sharedMem,
                        void*       stream)
{
    printf("  [TRACER] ENTER hipLaunchKernel\n");
    auto result = generic_hip_wrapper(g_original_table.hipLaunchKernel,
                                     "hipLaunchKernel",
                                     HIPAPI_hipLaunchKernel,
                                     func,
                                     gridDim,
                                     blockDim,
                                     args,
                                     sharedMem,
                                     stream);
    printf("  [TRACER] EXIT hipLaunchKernel\n");
    return result;
}

hipError_t
wrapped_hipDeviceSynchronize()
{
    printf("  [TRACER] ENTER hipDeviceSynchronize\n");
    auto result = generic_hip_wrapper(g_original_table.hipDeviceSynchronize,
                                     "hipDeviceSynchronize",
                                     HIPAPI_hipDeviceSynchronize);
    printf("  [TRACER] EXIT hipDeviceSynchronize\n");
    return result;
}

//=============================================================================
// CSV output function (flush buffer to file)
//=============================================================================

void
flush_trace_buffer_to_csv(const char* output_path)
{
    std::lock_guard<std::mutex> lock(g_trace_mutex);

    printf("\n[TRACER] Writing trace buffer to CSV: %s\n", output_path);
    printf("[TRACER] Total records: %zu\n", g_trace_buffer.size());

    std::ofstream csv(output_path);
    if(!csv.is_open())
    {
        printf("[TRACER ERROR] Failed to open CSV file: %s\n", output_path);
        return;
    }

    // Write CSV header
    csv << "\"API Name\",\"Correlation ID\",\"Thread ID\","
        << "\"Start (ns)\",\"End (ns)\",\"Duration (ns)\","
        << "\"Operation ID\",\"Return Value\"\n";

    // Write records
    for(const auto& record : g_trace_buffer)
    {
        const char* api_name    = get_api_name(record.operation);
        uint64_t    duration_ns = record.end_timestamp - record.start_timestamp;

        csv << "\"" << api_name << "\","
            << record.correlation_id_internal << ","
            << record.thread_id << ","
            << record.start_timestamp << ","
            << record.end_timestamp << ","
            << duration_ns << ","
            << record.operation << ","
            << record.return_value << "\n";
    }

    csv.flush();
    printf("[TRACER] CSV write complete - %zu records written\n", g_trace_buffer.size());
}

}  // anonymous namespace

//=============================================================================
// Exported API table modification function
//=============================================================================

extern "C" {

TRACER_API int
rocprofiler_set_api_table(const char* name,
                          uint64_t    lib_version,
                          uint64_t    lib_instance,
                          void**      tables,
                          uint64_t    num_tables)
{
    printf("\n[TRACER] ========================================\n");
    printf("[TRACER] rocprofiler_set_api_table called\n");
    printf("[TRACER]   Library: %s\n", name);
    printf("[TRACER]   Version: %llu\n", (unsigned long long) lib_version);
    printf("[TRACER]   Instance: %llu\n", (unsigned long long) lib_instance);
    printf("[TRACER]   Num tables: %llu\n", (unsigned long long) num_tables);
    printf("[TRACER] ========================================\n\n");

    if(strcmp(name, "hip") != 0)
    {
        printf("[TRACER] Unknown library: %s (expected 'hip')\n", name);
        return -1;
    }

    if(num_tables < 1 || tables == nullptr)
    {
        printf("[TRACER] Invalid tables parameter\n");
        return -1;
    }

    // Save pointer to the table we'll modify
    g_profiler_table = reinterpret_cast<HipDispatchTable*>(tables[0]);

    // Step 1: Save original function pointers (CRITICAL!)
    g_original_table = *g_profiler_table;
    printf("[TRACER] Saved original dispatch table (%llu bytes)\n",
           (unsigned long long) g_original_table.size);

    // Step 2: Replace with wrapped functions
    printf("[TRACER] Installing wrapper functions...\n");
    g_profiler_table->hipMalloc            = wrapped_hipMalloc;
    g_profiler_table->hipFree              = wrapped_hipFree;
    g_profiler_table->hipMemcpy            = wrapped_hipMemcpy;
    g_profiler_table->hipStreamCreate      = wrapped_hipStreamCreate;
    g_profiler_table->hipStreamDestroy     = wrapped_hipStreamDestroy;
    g_profiler_table->hipLaunchKernel      = wrapped_hipLaunchKernel;
    g_profiler_table->hipDeviceSynchronize = wrapped_hipDeviceSynchronize;

    printf("[TRACER] HIP dispatch table modified successfully\n");
    printf("[TRACER] Tracing is now active!\n\n");

    return 0;
}

}  // extern "C"

//=============================================================================
// DllMain - Write CSV on process detach
//=============================================================================

BOOL APIENTRY
DllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved)
{
    (void) hModule;
    (void) lpReserved;

    if(reason == DLL_PROCESS_DETACH)
    {
        printf("\n[TRACER] DLL_PROCESS_DETACH - Flushing trace buffer...\n");

        const char* output_path = getenv("ROCPROFILER_OUTPUT_FILE");
        if(!output_path || strlen(output_path) == 0)
        {
            output_path = "hip_trace.csv";
            printf("[TRACER] ROCPROFILER_OUTPUT_FILE not set, using default: %s\n",
                   output_path);
        }

        flush_trace_buffer_to_csv(output_path);
    }

    return TRUE;
}
