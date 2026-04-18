#pragma once

#include <cstdint>

// Forward declarations for dim3
struct dim3
{
    uint32_t x, y, z;
    dim3(uint32_t _x = 1, uint32_t _y = 1, uint32_t _z = 1) : x(_x), y(_y), z(_z) {}
};

// Mock HIP error codes
enum hipError_t
{
    hipSuccess = 0,
    hipErrorInvalidValue = 1,
    hipErrorMemoryAllocation = 2,
    hipErrorInvalidHandle = 3
};

// Mock HIP memory copy kinds
enum hipMemcpyKind
{
    hipMemcpyHostToHost = 0,
    hipMemcpyHostToDevice = 1,
    hipMemcpyDeviceToHost = 2,
    hipMemcpyDeviceToDevice = 3,
    hipMemcpyDefault = 4
};

// Mock HIP dispatch table structure
// Matches the layout expected by rocprofiler-register
struct HipDispatchTable
{
    uint64_t size;  // Must be first field - sizeof(HipDispatchTable)

    // Memory management APIs
    hipError_t (*hipMalloc)(void** ptr, size_t size);
    hipError_t (*hipFree)(void* ptr);
    hipError_t (*hipMemcpy)(void* dst, const void* src, size_t count, hipMemcpyKind kind);

    // Stream management APIs
    hipError_t (*hipStreamCreate)(void** stream);
    hipError_t (*hipStreamDestroy)(void* stream);

    // Kernel launch API
    hipError_t (*hipLaunchKernel)(const void* func, dim3 gridDim, dim3 blockDim,
                                   void** args, size_t sharedMem, void* stream);

    // Synchronization APIs
    hipError_t (*hipDeviceSynchronize)();
};

// Mock HIP API functions
#ifdef _WIN32
#    define HIP_API __declspec(dllexport)
#else
#    define HIP_API __attribute__((visibility("default")))
#endif

extern "C" {
// Initialization
HIP_API hipError_t hipInit(unsigned int flags);

// Memory management
HIP_API hipError_t hipMalloc(void** ptr, size_t size);
HIP_API hipError_t hipFree(void* ptr);
HIP_API hipError_t hipMemcpy(void* dst, const void* src, size_t count, hipMemcpyKind kind);

// Stream management
HIP_API hipError_t hipStreamCreate(void** stream);
HIP_API hipError_t hipStreamDestroy(void* stream);

// Kernel launch
HIP_API hipError_t hipLaunchKernel(const void* func, dim3 gridDim, dim3 blockDim,
                                    void** args, size_t sharedMem, void* stream);

// Synchronization
HIP_API hipError_t hipDeviceSynchronize();
}
