#include <cstdint>
#include <cstdio>

#ifdef _WIN32
#    define TOOL_API __declspec(dllexport)
#else
#    define TOOL_API __attribute__((visibility("default")))
#endif

extern "C" {

// This symbol triggers rocprofiler-register to load the SDK
TOOL_API void*
rocprofiler_configure(uint32_t    version,
                      const char* runtime_version,
                      uint32_t    priority,
                      void*       client_id)
{
    printf("\n=== MOCK TOOL ===\n");
    printf("Tool library configured!\n");
    printf("  Version: %u\n", version);
    printf("  Runtime: %s\n", runtime_version ? runtime_version : "unknown");
    printf("  Priority: %u\n", priority);
    printf("=================\n\n");

    return nullptr;  // Return tool config (can be null for POC)
}

}  // extern "C"
