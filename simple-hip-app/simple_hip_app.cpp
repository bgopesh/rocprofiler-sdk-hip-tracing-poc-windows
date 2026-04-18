/**
 * Simple HIP Application - Vector Addition
 *
 * This is a minimal HIP application for testing rocporfv3-poc.
 * It performs vector addition: C = A + B
 */

#include <cstdio>
#include <cstring>

// Forward declarations for HIP APIs (from mock-hip-runtime)
extern "C" {

struct dim3 {
    unsigned int x, y, z;
    dim3(unsigned int _x = 1, unsigned int _y = 1, unsigned int _z = 1)
        : x(_x), y(_y), z(_z) {}
};

enum hipError_t {
    hipSuccess = 0,
    hipErrorInvalidValue = 1
};

enum hipMemcpyKind {
    hipMemcpyHostToDevice = 1,
    hipMemcpyDeviceToHost = 2
};

// HIP API declarations
hipError_t hipInit(unsigned int flags);
hipError_t hipMalloc(void** ptr, size_t size);
hipError_t hipFree(void* ptr);
hipError_t hipMemcpy(void* dst, const void* src, size_t count, hipMemcpyKind kind);
hipError_t hipLaunchKernel(const void* func, dim3 gridDim, dim3 blockDim,
                          void** args, size_t sharedMem, void* stream);
hipError_t hipDeviceSynchronize();

} // extern "C"

// Vector size
const int N = 1024;

int main(int argc, char** argv)
{
    printf("========================================\n");
    printf("  Simple HIP Application - Vector Add  \n");
    printf("========================================\n");
    printf("Vector size: %d elements\n\n", N);

    // Initialize HIP
    hipError_t err = hipInit(0);
    if (err != hipSuccess) {
        printf("ERROR: hipInit failed\n");
        return 1;
    }
    printf("[1/7] HIP initialized\n");

    // Allocate host memory
    float* h_A = new float[N];
    float* h_B = new float[N];
    float* h_C = new float[N];

    // Initialize input vectors
    for (int i = 0; i < N; i++) {
        h_A[i] = static_cast<float>(i);
        h_B[i] = static_cast<float>(i * 2);
    }
    printf("[2/7] Host vectors initialized\n");

    // Allocate device memory
    void* d_A = nullptr;
    void* d_B = nullptr;
    void* d_C = nullptr;

    size_t bytes = N * sizeof(float);

    err = hipMalloc(&d_A, bytes);
    if (err != hipSuccess) {
        printf("ERROR: hipMalloc failed for d_A\n");
        return 1;
    }

    err = hipMalloc(&d_B, bytes);
    if (err != hipSuccess) {
        printf("ERROR: hipMalloc failed for d_B\n");
        return 1;
    }

    err = hipMalloc(&d_C, bytes);
    if (err != hipSuccess) {
        printf("ERROR: hipMalloc failed for d_C\n");
        return 1;
    }
    printf("[3/7] Device memory allocated (3 x %zu bytes)\n", bytes);

    // Copy input vectors to device
    err = hipMemcpy(d_A, h_A, bytes, hipMemcpyHostToDevice);
    if (err != hipSuccess) {
        printf("ERROR: hipMemcpy H2D failed for A\n");
        return 1;
    }

    err = hipMemcpy(d_B, h_B, bytes, hipMemcpyHostToDevice);
    if (err != hipSuccess) {
        printf("ERROR: hipMemcpy H2D failed for B\n");
        return 1;
    }
    printf("[4/7] Input vectors copied to device\n");

    // Launch kernel (mock - doesn't actually compute)
    dim3 grid(N / 256);
    dim3 block(256);

    err = hipLaunchKernel(nullptr, grid, block, nullptr, 0, nullptr);
    if (err != hipSuccess) {
        printf("ERROR: hipLaunchKernel failed\n");
        return 1;
    }
    printf("[5/7] Kernel launched (grid=%d, block=%d)\n", grid.x, block.x);

    // Synchronize
    err = hipDeviceSynchronize();
    if (err != hipSuccess) {
        printf("ERROR: hipDeviceSynchronize failed\n");
        return 1;
    }
    printf("[6/7] Device synchronized\n");

    // Copy result back to host
    err = hipMemcpy(h_C, d_C, bytes, hipMemcpyDeviceToHost);
    if (err != hipSuccess) {
        printf("ERROR: hipMemcpy D2H failed\n");
        return 1;
    }
    printf("[7/7] Result copied back to host\n");

    // Note: Since this is a mock runtime, h_C will be uninitialized
    // In a real HIP application, we would verify the results here

    // Cleanup
    hipFree(d_A);
    hipFree(d_B);
    hipFree(d_C);

    delete[] h_A;
    delete[] h_B;
    delete[] h_C;

    printf("\n========================================\n");
    printf("  Vector addition completed successfully!\n");
    printf("========================================\n");

    return 0;
}
