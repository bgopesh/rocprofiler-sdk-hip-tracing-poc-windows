# rocporfv3-poc Usage Guide

## Overview

`rocporfv3-poc.py` is a command-line tool for tracing HIP applications on Windows, modeled after the Linux `rocprofv3` tool.

## Basic Usage

```bash
rocporfv3-poc.py --hip-trace -- <application> [app_args...]
```

## Command-Line Options

### Tracing Options

- `--hip-trace` - Enable HIP API tracing (required)
- `--kernel-trace` - Enable kernel dispatch tracing (placeholder)
- `--memory-copy-trace` - Enable memory copy tracing (placeholder)

### I/O Options

- `-o <filename>`, `--output-file <filename>` - Specify output CSV filename (default: hip_trace_output.csv)
- `-d <directory>`, `--output-directory <directory>` - Specify output directory (default: current directory)

### Advanced Options

- `-v`, `--verbose` - Enable verbose output (shows environment variables)
- `--test-mode` - Run the built-in test application

## Examples

### 1. Trace the Built-in Test Application

```bash
python rocporfv3-poc.py --hip-trace --test-mode
```

**Output:**
```
[rocporfv3-poc] Trace output: C:\...\hip_trace_output.csv
[rocporfv3-poc] Total API calls captured: 8
[SUCCESS] Tracing completed successfully!
```

### 2. Trace a Custom HIP Application

```bash
python rocporfv3-poc.py --hip-trace -- C:\path\to\myapp.exe arg1 arg2
```

### 3. Trace with Custom Output File

```bash
python rocporfv3-poc.py --hip-trace -o my_results.csv -- myapp.exe
```

### 4. Trace with Custom Output Directory

```bash
python rocporfv3-poc.py --hip-trace -d C:\traces -- myapp.exe
```

### 5. Verbose Mode (Show Environment Variables)

```bash
python rocporfv3-poc.py --hip-trace --verbose -- myapp.exe
```

**Output:**
```
[rocporfv3-poc] Environment Configuration:
  ROCPROFILER_OUTPUT_FILE = hip_trace_output.csv
  ROCPROFILER_REGISTER_LIBRARY = C:\...\mock-sdk-tracer.dll
  ROCPROFILER_REGISTER_VERBOSE = 1
  ROCPROF_HIP_COMPILER_TRACE = 1
  ROCPROF_HIP_RUNTIME_TRACE = 1
```

## Understanding the Arguments

### Double-Dash Separator ("--")

The `--` separates rocporfv3-poc arguments from application arguments:

```
rocporfv3-poc.py [rocporfv3-poc options] -- [application] [application args]
                 ^^^^^^^^^^^^^^^^^^^^        ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
                 Options for tracer          Options for your app
```

**Example:**
```bash
# Correct
python rocporfv3-poc.py --hip-trace -- myapp.exe --myapp-option value

# Incorrect (will fail)
python rocporfv3-poc.py --hip-trace myapp.exe --myapp-option value
```

### Using with Absolute or Relative Paths

**Absolute path (recommended):**
```bash
python rocporfv3-poc.py --hip-trace -- C:\full\path\to\app.exe
```

**Relative path:**
```bash
python rocporfv3-poc.py --hip-trace -- .\build\Release\app.exe
```

## Output Format

The tracing generates a CSV file with the following columns:

```csv
"API Name","Correlation ID","Thread ID","Start (ns)","End (ns)","Duration (ns)","Operation ID","Return Value"
```

**Example:**
```csv
"hipMalloc",1,14656,1038572151610,1038572161010,9400,0,0
"hipMemcpy",2,14656,1038572164910,1038572165610,700,2,0
"hipFree",3,14656,1038572184610,1038572193910,9300,1,0
```

### Columns Explained:

- **API Name**: HIP function name (hipMalloc, hipMemcpy, etc.)
- **Correlation ID**: Sequential trace ID (starts at 1)
- **Thread ID**: Windows thread ID
- **Start (ns)**: Start timestamp in nanoseconds (QueryPerformanceCounter)
- **End (ns)**: End timestamp in nanoseconds
- **Duration (ns)**: Duration in nanoseconds (End - Start)
- **Operation ID**: Internal API ID (0=hipMalloc, 1=hipFree, 2=hipMemcpy, etc.)
- **Return Value**: Function return code (0=success, non-zero=error)

## Environment Variables

The script sets the following environment variables for the traced application:

| Variable | Purpose | Default |
|----------|---------|---------|
| `ROCPROFILER_REGISTER_LIBRARY` | Path to tracer DLL | `mock-sdk-tracer.dll` |
| `ROCPROFILER_OUTPUT_FILE` | Output CSV filename | `hip_trace_output.csv` |
| `ROCPROFILER_REGISTER_VERBOSE` | Enable verbose logging | `0` (off) |
| `ROCPROF_HIP_RUNTIME_TRACE` | Enable HIP runtime API tracing | Set by `--hip-trace` |
| `ROCPROF_HIP_COMPILER_TRACE` | Enable HIP compiler API tracing | Set by `--hip-trace` |

**Note:** These can be overridden by the application if it calls `_putenv_s()` or `SetEnvironmentVariable()`.

## Troubleshooting

### Application Not Found

**Error:**
```
[ERROR] Application not found: myapp.exe
```

**Solution:**
- Use absolute path: `C:\full\path\to\myapp.exe`
- Or ensure the application is in the current directory
- Check that the path is correct

### No Trace Output Generated

**Warning:**
```
[WARNING] CSV output file not found: hip_trace_output.csv
Tracing may not have been enabled or application did not use HIP APIs.
```

**Possible causes:**
1. Application doesn't use HIP APIs
2. Application overrides `ROCPROFILER_OUTPUT_FILE` environment variable
3. Application crashed before DLL cleanup
4. Tracer DLL not loaded correctly

**Solutions:**
- Use `--verbose` to check environment variables
- Check if application is linked to mock-hip-runtime.dll
- Ensure application doesn't override environment variables

### DLLs Not Found

**Error:**
```
[ERROR] Tracer DLL not found: C:\...\mock-sdk-tracer.dll
Please build the project first.
```

**Solution:**
- Run the build first:
  ```bash
  cd build
  cmake --build . --config Release
  ```

## Comparison with Linux rocprofv3

### Similarities:
- `--hip-trace` flag for HIP API tracing
- `--` separator for application arguments
- `-o` for output file, `-d` for output directory
- Environment variable-based configuration

### Differences:
- Windows uses DLL loading instead of `LD_PRELOAD`
- No `--stats` or `--summary` options (removed for POC simplicity)
- No counter collection (`--pmc`) support yet
- No multi-pass execution support yet
- Limited to HIP tracing (no HSA, KFD, etc. yet)

## Advanced Usage

### Using with MPI Applications (Future)

```bash
# Not yet implemented, but planned:
mpirun -n 4 python rocporfv3-poc.py --hip-trace -- myapp.exe
```

### Tracing Specific Functions (Future)

```bash
# Not yet implemented, but planned:
python rocporfv3-poc.py --hip-trace --filter "hipMalloc|hipFree" -- myapp.exe
```

## Exit Codes

The script returns the exit code of the traced application:
- `0` - Success
- Non-zero - Application error or tracing failure

## Getting Help

```bash
python rocporfv3-poc.py --help
```

**Output:**
```
usage: rocporfv3-poc [-h] [-o OUTPUT_FILE] [-d OUTPUT_DIRECTORY]
                     [--hip-trace] [--kernel-trace] [--memory-copy-trace]
                     [-v] [--test-mode]

ROCProfiler HIP Tracing POC - Windows Version

...
```
