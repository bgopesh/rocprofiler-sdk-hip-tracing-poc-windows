#include <cstdio>
#include <cstdlib>
#include <cstring>

// Include mock HIP headers
extern "C" {

struct dim3
{
    unsigned int x, y, z;
    dim3(unsigned int _x = 1, unsigned int _y = 1, unsigned int _z = 1) : x(_x), y(_y), z(_z) {}
};

enum hipError_t
{
    hipSuccess = 0
};

enum hipMemcpyKind
{
    hipMemcpyHostToDevice = 1,
    hipMemcpyDeviceToHost = 2
};

// HIP API declarations
hipError_t hipInit(unsigned int flags);
hipError_t hipMalloc(void** ptr, size_t size);
hipError_t hipFree(void* ptr);
hipError_t hipMemcpy(void* dst, const void* src, size_t count, hipMemcpyKind kind);
hipError_t hipStreamCreate(void** stream);
hipError_t hipStreamDestroy(void* stream);
hipError_t hipLaunchKernel(const void* func, dim3 gridDim, dim3 blockDim,
                          void** args, size_t sharedMem, void* stream);
hipError_t hipDeviceSynchronize();
}

int main()
{
    printf("================================================================================\n");
    printf("                    HIP Tracing POC - Test Application\n");
    printf("================================================================================\n");
    printf("\n");

    // Set environment variables (in case not set by Python script)
    _putenv_s("ROCPROFILER_REGISTER_LIBRARY", "mock-sdk-tracer.dll");
    _putenv_s("ROCPROFILER_REGISTER_VERBOSE", "1");
    _putenv_s("ROCPROFILER_OUTPUT_FILE", "hip_trace_output.csv");

    printf("[TEST APP] Environment configured:\n");
    printf("  ROCPROFILER_REGISTER_LIBRARY = %s\n", getenv("ROCPROFILER_REGISTER_LIBRARY"));
    printf("  ROCPROFILER_OUTPUT_FILE = %s\n", getenv("ROCPROFILER_OUTPUT_FILE"));
    printf("\n");

    // Test 0: Initialize HIP (triggers registration)
    printf("[TEST APP] === Test 0: HIP Initialization ===\n");
    hipError_t result = hipInit(0);
    if(result == hipSuccess)
    {
        printf("[TEST APP] ✓ hipInit successful\n");
    }
    else
    {
        printf("[TEST APP] ✗ hipInit failed with code %d\n", result);
        return 1;
    }
    printf("\n");

    // Test 1: Memory allocation
    printf("[TEST APP] === Test 1: Memory Allocation ===\n");
    void* device_ptr = nullptr;
    result = hipMalloc(&device_ptr, 1024 * 1024);  // 1 MB
    if(result == hipSuccess)
    {
        printf("[TEST APP] ✓ Allocated 1MB device memory at %p\n", device_ptr);
    }
    else
    {
        printf("[TEST APP] ✗ hipMalloc failed\n");
        return 1;
    }
    printf("\n");

    // Test 2: Memory copy (H2D)
    printf("[TEST APP] === Test 2: Memory Copy (Host to Device) ===\n");
    char host_data[256];
    strcpy(host_data, "Hello HIP Tracing POC!");
    result = hipMemcpy(device_ptr, host_data, 256, hipMemcpyHostToDevice);
    if(result == hipSuccess)
    {
        printf("[TEST APP] ✓ Copied 256 bytes to device\n");
    }
    else
    {
        printf("[TEST APP] ✗ hipMemcpy H2D failed\n");
    }
    printf("\n");

    // Test 3: Stream creation
    printf("[TEST APP] === Test 3: Stream Creation ===\n");
    void* stream = nullptr;
    result = hipStreamCreate(&stream);
    if(result == hipSuccess)
    {
        printf("[TEST APP] ✓ Created stream: %p\n", stream);
    }
    else
    {
        printf("[TEST APP] ✗ hipStreamCreate failed\n");
    }
    printf("\n");

    // Test 4: Mock kernel launch
    printf("[TEST APP] === Test 4: Kernel Launch ===\n");
    dim3 grid(1, 1, 1);
    dim3 block(256, 1, 1);
    result = hipLaunchKernel(nullptr, grid, block, nullptr, 0, stream);
    if(result == hipSuccess)
    {
        printf("[TEST APP] ✓ Launched kernel with grid=(1,1,1), block=(256,1,1)\n");
    }
    else
    {
        printf("[TEST APP] ✗ hipLaunchKernel failed\n");
    }
    printf("\n");

    // Test 5: Device synchronization
    printf("[TEST APP] === Test 5: Device Synchronization ===\n");
    result = hipDeviceSynchronize();
    if(result == hipSuccess)
    {
        printf("[TEST APP] ✓ Device synchronized\n");
    }
    else
    {
        printf("[TEST APP] ✗ hipDeviceSynchronize failed\n");
    }
    printf("\n");

    // Test 6: Memory copy (D2H)
    printf("[TEST APP] === Test 6: Memory Copy (Device to Host) ===\n");
    char host_result[256] = {0};
    result = hipMemcpy(host_result, device_ptr, 256, hipMemcpyDeviceToHost);
    if(result == hipSuccess)
    {
        printf("[TEST APP] ✓ Copied 256 bytes from device\n");
        printf("[TEST APP] Data: \"%s\"\n", host_result);
    }
    else
    {
        printf("[TEST APP] ✗ hipMemcpy D2H failed\n");
    }
    printf("\n");

    // Test 7: Stream destruction
    printf("[TEST APP] === Test 7: Stream Destruction ===\n");
    result = hipStreamDestroy(stream);
    if(result == hipSuccess)
    {
        printf("[TEST APP] ✓ Destroyed stream\n");
    }
    else
    {
        printf("[TEST APP] ✗ hipStreamDestroy failed\n");
    }
    printf("\n");

    // Test 8: Memory deallocation
    printf("[TEST APP] === Test 8: Memory Deallocation ===\n");
    result = hipFree(device_ptr);
    if(result == hipSuccess)
    {
        printf("[TEST APP] ✓ Freed device memory\n");
    }
    else
    {
        printf("[TEST APP] ✗ hipFree failed\n");
    }
    printf("\n");

    // Summary
    printf("================================================================================\n");
    printf("                           All Tests Complete!\n");
    printf("================================================================================\n");
    printf("\n");
    printf("[TEST APP] CSV output should be written to: hip_trace_output.csv\n");
    printf("[TEST APP] Run 'python rocporfv3-poc.py' to analyze results\n");
    printf("\n");

    return 0;
}
