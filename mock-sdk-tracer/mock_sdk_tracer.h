#pragma once

#include <cstdint>

//=============================================================================
// HIP API Operation IDs (matching rocprofiler-sdk pattern)
//=============================================================================
enum HipApiId : uint32_t
{
    HIPAPI_hipMalloc            = 0,
    HIPAPI_hipFree              = 1,
    HIPAPI_hipMemcpy            = 2,
    HIPAPI_hipStreamCreate      = 3,
    HIPAPI_hipStreamDestroy     = 4,
    HIPAPI_hipLaunchKernel      = 5,
    HIPAPI_hipDeviceSynchronize = 6,
    HIPAPI_COUNT                = 7
};

//=============================================================================
// Buffer Tracing Record Structures
// Modeled after rocprofiler_buffer_tracing_hip_api_record_t
//=============================================================================

// Basic trace record (without arguments)
struct hip_api_record_t
{
    uint64_t size;                     // sizeof(hip_api_record_t)
    uint32_t kind;                     // Buffer tracing kind (0=runtime, 1=compiler)
    uint32_t operation;                // HIP API ID (HipApiId enum)
    uint64_t correlation_id_internal;  // Sequential trace ID
    uint64_t start_timestamp;          // Nanoseconds from QueryPerformanceCounter
    uint64_t end_timestamp;            // Nanoseconds from QueryPerformanceCounter
    uint64_t thread_id;                // GetCurrentThreadId()
};

// Extended record with arguments and return value
// Modeled after rocprofiler_buffer_tracing_hip_api_ext_record_t
struct hip_api_ext_record_t : hip_api_record_t
{
    // Simplified argument union (real rocprofiler-sdk has full arg structures)
    union
    {
        struct
        {
            void** ptr;
            size_t size;
        } hipMalloc_args;

        struct
        {
            void* ptr;
        } hipFree_args;

        struct
        {
            void*    dst;
            const void* src;
            size_t   count;
            int      kind;
        } hipMemcpy_args;

        struct
        {
            void** stream;
        } hipStreamCreate_args;

        struct
        {
            void* stream;
        } hipStreamDestroy_args;

        struct
        {
            const void* func;
            uint32_t    gridDimX, gridDimY, gridDimZ;
            uint32_t    blockDimX, blockDimY, blockDimZ;
            size_t      sharedMem;
            void*       stream;
        } hipLaunchKernel_args;

        // hipDeviceSynchronize has no args
    } args;

    int return_value;  // hipSuccess, hipError*, etc.
};

//=============================================================================
// Export for rocprofiler-register integration
//=============================================================================

#ifdef _WIN32
#    define TRACER_API __declspec(dllexport)
#else
#    define TRACER_API __attribute__((visibility("default")))
#endif

extern "C" {
// This function is called by rocprofiler-register when it modifies the HIP dispatch table
TRACER_API int rocprofiler_set_api_table(const char* name,
                                         uint64_t    lib_version,
                                         uint64_t    lib_instance,
                                         void**      tables,
                                         uint64_t    num_tables);
}
