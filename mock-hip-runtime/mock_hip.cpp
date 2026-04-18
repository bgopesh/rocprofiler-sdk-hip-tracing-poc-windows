#include "mock_hip.h"

#include <rocprofiler-register/rocprofiler-register.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

// Define the import symbol for rocprofiler-register
// This must be defined before using ROCPROFILER_REGISTER_IMPORT_FUNC macro
ROCPROFILER_REGISTER_DEFINE_IMPORT(hip, ROCPROFILER_REGISTER_COMPUTE_VERSION_3(6, 4, 0))

namespace
{
// Original dispatch table (unmodified, always points to mock implementations)
HipDispatchTable original_table = {};

// Profiler-modifiable dispatch table (what the application uses)
// This may be modified by rocprofiler-sdk to insert wrappers
HipDispatchTable profiler_table = {};

// Thread-safe initialization
std::once_flag init_flag;

// Mock allocations for tracking (simple counter)
uint64_t allocation_counter = 0;

//=============================================================================
// Mock HIP function implementations
//=============================================================================

hipError_t
mock_hipMalloc_impl(void** ptr, size_t size)
{
    printf("  [MOCK HIP] hipMalloc(%zu bytes)\n", size);
    *ptr = malloc(size);
    if(*ptr == nullptr)
    {
        printf("  [MOCK HIP] hipMalloc FAILED - malloc returned NULL\n");
        return hipErrorMemoryAllocation;
    }
    allocation_counter++;
    return hipSuccess;
}

hipError_t
mock_hipFree_impl(void* ptr)
{
    printf("  [MOCK HIP] hipFree(%p)\n", ptr);
    if(ptr == nullptr)
    {
        printf("  [MOCK HIP] hipFree WARNING - freeing NULL pointer\n");
        return hipErrorInvalidHandle;
    }
    free(ptr);
    return hipSuccess;
}

hipError_t
mock_hipMemcpy_impl(void* dst, const void* src, size_t count, hipMemcpyKind kind)
{
    const char* kind_str = "Unknown";
    switch(kind)
    {
        case hipMemcpyHostToHost: kind_str = "HostToHost"; break;
        case hipMemcpyHostToDevice: kind_str = "HostToDevice"; break;
        case hipMemcpyDeviceToHost: kind_str = "DeviceToHost"; break;
        case hipMemcpyDeviceToDevice: kind_str = "DeviceToDevice"; break;
        case hipMemcpyDefault: kind_str = "Default"; break;
    }
    printf("  [MOCK HIP] hipMemcpy(%zu bytes, kind=%s)\n", count, kind_str);

    if(dst == nullptr || src == nullptr)
    {
        printf("  [MOCK HIP] hipMemcpy FAILED - NULL pointer\n");
        return hipErrorInvalidValue;
    }

    memcpy(dst, src, count);
    return hipSuccess;
}

hipError_t
mock_hipStreamCreate_impl(void** stream)
{
    printf("  [MOCK HIP] hipStreamCreate()\n");
    // Mock stream is just a dummy pointer (use address of counter)
    *stream = reinterpret_cast<void*>(++allocation_counter);
    printf("  [MOCK HIP] Created stream: %p\n", *stream);
    return hipSuccess;
}

hipError_t
mock_hipStreamDestroy_impl(void* stream)
{
    printf("  [MOCK HIP] hipStreamDestroy(%p)\n", stream);
    if(stream == nullptr)
    {
        printf("  [MOCK HIP] hipStreamDestroy WARNING - NULL stream\n");
        return hipErrorInvalidHandle;
    }
    return hipSuccess;
}

hipError_t
mock_hipLaunchKernel_impl(const void*  func,
                          dim3         gridDim,
                          dim3         blockDim,
                          void**       args,
                          size_t       sharedMem,
                          void*        stream)
{
    printf("  [MOCK HIP] hipLaunchKernel(func=%p, grid=(%u,%u,%u), block=(%u,%u,%u), "
           "sharedMem=%zu, stream=%p)\n",
           func,
           gridDim.x,
           gridDim.y,
           gridDim.z,
           blockDim.x,
           blockDim.y,
           blockDim.z,
           sharedMem,
           stream);

    // Mock kernel launch - just print and return success
    printf("  [MOCK HIP] Kernel launch simulated\n");
    return hipSuccess;
}

hipError_t
mock_hipDeviceSynchronize_impl()
{
    printf("  [MOCK HIP] hipDeviceSynchronize()\n");
    // Mock synchronization - nothing to actually sync
    printf("  [MOCK HIP] Device synchronized\n");
    return hipSuccess;
}

//=============================================================================
// Dispatch table construction and registration
//=============================================================================

void
construct_dispatch_table()
{
    printf("  [MOCK HIP] Constructing dispatch table...\n");

    // Fill original table with mock implementations
    original_table.size                 = sizeof(HipDispatchTable);
    original_table.hipMalloc            = &mock_hipMalloc_impl;
    original_table.hipFree              = &mock_hipFree_impl;
    original_table.hipMemcpy            = &mock_hipMemcpy_impl;
    original_table.hipStreamCreate      = &mock_hipStreamCreate_impl;
    original_table.hipStreamDestroy     = &mock_hipStreamDestroy_impl;
    original_table.hipLaunchKernel      = &mock_hipLaunchKernel_impl;
    original_table.hipDeviceSynchronize = &mock_hipDeviceSynchronize_impl;

    // Copy to profiler table (profilers can modify this)
    profiler_table = original_table;

    printf("  [MOCK HIP] Dispatch table constructed (size=%llu bytes)\n",
           (unsigned long long) original_table.size);
}

void
register_with_rocprofiler()
{
    printf("  [MOCK HIP] Registering with rocprofiler-register...\n");

    // Construct dispatch table
    construct_dispatch_table();

    // Get the table pointer as void* (profiler can modify this)
    void* profiler_table_ptr = static_cast<void*>(&profiler_table);

    // Register with rocprofiler-register
    // The library name "hip" and version match the DEFINE_IMPORT
    auto lib_id = rocprofiler_register_library_indentifier_t{};
    auto result = rocprofiler_register_library_api_table(
        "hip",                                            // Library name
        &ROCPROFILER_REGISTER_IMPORT_FUNC(hip),           // Import function
        ROCPROFILER_REGISTER_COMPUTE_VERSION_3(6, 4, 0),  // Version
        &profiler_table_ptr,                              // Dispatch table pointer
        1,                                                // Number of tables
        &lib_id);                                         // Registration ID

    if(result == ROCP_REG_SUCCESS)
    {
        printf("  [MOCK HIP] Registration successful! ID: %llu\n",
               (unsigned long long) lib_id.handle);
    }
    else
    {
        printf("  [MOCK HIP] Registration returned code: %d\n", result);
    }
}

void
initialize_hip()
{
    printf("  [MOCK HIP] Initializing...\n");
    register_with_rocprofiler();
}

}  // namespace

//=============================================================================
// Public HIP API implementations
//=============================================================================

extern "C" {

HIP_API hipError_t
hipInit(unsigned int flags)
{
    (void) flags;
    printf("[HIP API] hipInit(flags=%u)\n", flags);
    std::call_once(init_flag, initialize_hip);
    return hipSuccess;
}

HIP_API hipError_t
hipMalloc(void** ptr, size_t size)
{
    // Call through the profiler table (which may have been wrapped by tracer)
    return profiler_table.hipMalloc(ptr, size);
}

HIP_API hipError_t
hipFree(void* ptr)
{
    return profiler_table.hipFree(ptr);
}

HIP_API hipError_t
hipMemcpy(void* dst, const void* src, size_t count, hipMemcpyKind kind)
{
    return profiler_table.hipMemcpy(dst, src, count, kind);
}

HIP_API hipError_t
hipStreamCreate(void** stream)
{
    return profiler_table.hipStreamCreate(stream);
}

HIP_API hipError_t
hipStreamDestroy(void* stream)
{
    return profiler_table.hipStreamDestroy(stream);
}

HIP_API hipError_t
hipLaunchKernel(const void* func,
                dim3        gridDim,
                dim3        blockDim,
                void**      args,
                size_t      sharedMem,
                void*       stream)
{
    return profiler_table.hipLaunchKernel(func, gridDim, blockDim, args, sharedMem, stream);
}

HIP_API hipError_t
hipDeviceSynchronize()
{
    return profiler_table.hipDeviceSynchronize();
}

}  // extern "C"
