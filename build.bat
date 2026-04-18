@echo off
REM Build script for ROCProfiler HIP Tracing POC on Windows

echo ============================================
echo ROCProfiler HIP Tracing POC - Build Script
echo ============================================

REM Create build directory
if not exist build mkdir build
cd build

REM Configure with CMake
echo.
echo [1/3] Configuring CMake...
cmake .. -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_PREFIX_PATH=C:/opt/rocm ^
    -DCMAKE_BUILD_TYPE=Release

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed!
    cd ..
    exit /b 1
)

REM Build
echo.
echo [2/3] Building...
cmake --build . --config Release

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    cd ..
    exit /b 1
)

REM Success
echo.
echo [3/3] Build complete!
echo.
echo Output directory: %cd%\Release
echo.
echo Next steps:
echo   1. Run: python ..\rocporfv3-poc.py
echo   2. Or run test-hip-app.exe directly from build\Release\
echo.
cd ..
