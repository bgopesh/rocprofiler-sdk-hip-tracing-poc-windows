# ROCProfiler HIP Tracing POC

A proof-of-concept demonstrating end-to-end HIP API tracing on Windows using rocprofiler-register.

## Overview

This POC demonstrates:
- **HIP API interception** using rocprofiler-register dispatch table modification
- **High-precision timing** with QueryPerformanceCounter (nanosecond resolution)
- **CSV trace output** compatible with rocprofiler-sdk format
- **Python analysis script** for statistics and visualization

## Architecture

```
rocporfv3-poc.py
   ↓
test-hip-app.exe
   ↓
mock-hip-runtime.dll (registers with rocprofiler-register)
   ↓
rocprofiler-register.dll (loads SDK from env var)
   ↓
mock-sdk-tracer.dll (wraps HIP functions, captures timing)
   ↓
hip_trace_output.csv
```

## Components

1. **mock-hip-runtime/** - Mock HIP library with dispatch table
2. **mock-sdk-tracer/** - Tracing SDK with generic wrapper pattern
3. **mock-tool/** - Tool detection library (exports `rocprofiler_configure`)
4. **test-hip-app/** - Test application exercising HIP APIs
5. **rocporfv3-poc.py** - Python driver script

## Quick Start

### Build

```bash
cd C:\Users\gobhardw\workarea\rocprofiler-sdk-hip-tracing-poc
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=C:/opt/rocm
cmake --build . --config Release
```

### Run (New Command-Line Interface)

**Trace the built-in test application:**
```bash
python rocporfv3-poc.py --hip-trace --test-mode
```

**Trace any HIP application:**
```bash
python rocporfv3-poc.py --hip-trace -- <application.exe> [args...]
```

**Examples:**
```bash
# With custom output file
python rocporfv3-poc.py --hip-trace -o results.csv -- myapp.exe

# With verbose output
python rocporfv3-poc.py --hip-trace --verbose -- myapp.exe

# Trace application with arguments
python rocporfv3-poc.py --hip-trace -- myapp.exe --arg1 --arg2
```

See [USAGE.md](USAGE.md) for detailed documentation.

### Run (Manual Method)

You can also run the test application directly:

```bash
cd build/test-hip-app/Release
set ROCPROFILER_REGISTER_LIBRARY=mock-sdk-tracer.dll
set ROCPROFILER_OUTPUT_FILE=hip_trace_output.csv
test-hip-app.exe
```

## Implementation Details

### Timing

Uses Windows QueryPerformanceCounter for nanosecond-precision timestamps:
- Captured immediately before original function call
- Captured immediately after function returns
- Mimics rocprofiler-sdk's `clock_gettime(CLOCK_BOOTTIME)` pattern

### Dispatch Table Pattern

Follows the two-table pattern from rocprofiler-register-windows-poc:
- **Original table**: Immutable, contains mock HIP implementations
- **Profiler table**: Modifiable by SDK, starts as copy of original

### Generic Wrapper

All HIP APIs use a single `generic_hip_wrapper<>` template (matches rocprofiler-sdk):
```cpp
template<typename RetT, typename... Args>
RetT generic_hip_wrapper(RetT (*original_func)(Args...), 
                        const char* api_name,
                        uint32_t operation_id,
                        Args... args)
```

### Trace Records

Uses rocprofiler-sdk-compatible structures:
```cpp
struct hip_api_record_t {
    uint64_t size;
    uint32_t kind;                     // runtime/compiler
    uint32_t operation;                // API ID
    uint64_t correlation_id_internal;
    uint64_t start_timestamp;          // nanoseconds
    uint64_t end_timestamp;            // nanoseconds
    uint64_t thread_id;
};
```

## CSV Output Format

```csv
"API Name","Correlation ID","Thread ID","Start (ns)","End (ns)","Duration (ns)","Operation ID","Return Value"
"hipMalloc",1,11532,1006633901881,1006633909681,7800,0,0
"hipMemcpy",2,11532,1006633914181,1006633914881,700,2,0
...
```

## Success Criteria ✓

- [x] All 4 DLLs build successfully
- [x] Test application runs without crashes
- [x] Registration flow completes
- [x] All HIP API calls traced
- [x] CSV output generated
- [x] Timing data accurate (nanoseconds)
- [x] Correlation IDs sequential
- [x] Thread IDs captured
- [x] Python script analyzes and displays statistics

## Sample Output

```
API Call Summary:
API Name                  Calls    Total (ns)      Avg (ns)     Min (ns)     Max (ns)     %       
----------------------------------------------------------------------------------------------------
hipMalloc                 1        7,800           7800         7,800        7,800        36.45   
hipFree                   1        9,100           9100         9,100        9,100        42.52   
hipLaunchKernel           1        1,800           1800         1,800        1,800        8.41    
hipMemcpy                 2        1,100           550          400          700          5.14    
hipDeviceSynchronize      1        700             700          700          700          3.27    
hipStreamCreate           1        600             600          600          600          2.80    
hipStreamDestroy          1        300             300          300          300          1.40    
```

## Key Implementation Patterns (from rocprofiler-sdk)

1. **Template-based wrappers** - Generic wrapper for all APIs
2. **Two-phase timing** - Start before call, end after
3. **Operation IDs** - Enumerate APIs (0=hipMalloc, 1=hipFree, ...)
4. **Correlation ID counter** - Atomic increment for thread safety
5. **Buffer storage** - Vector with mutex (simplified vs. double-buffering)
6. **DllMain cleanup** - Write CSV on process detach

## Dependencies

- Windows 10/11
- Visual Studio 2022
- CMake 3.21+
- Python 3.6+
- rocprofiler-register (C:/opt/rocm)

## Next Steps

To extend this POC:
1. Add more HIP APIs to dispatch table
2. Implement argument capture in extended records
3. Add asynchronous buffer-based collection
4. Support multi-threaded tracing
5. Add JSON output format
6. Implement filter configuration
