cmake_minimum_required(VERSION 3.21)
project(rocprofiler-hip-tracing-poc VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find rocprofiler-register package
set(CMAKE_PREFIX_PATH "C:/opt/rocm" ${CMAKE_PREFIX_PATH})
find_package(rocprofiler-register REQUIRED)

message(STATUS "Found rocprofiler-register: ${rocprofiler-register_DIR}")

# Build components
add_subdirectory(mock-hip-runtime)
add_subdirectory(mock-sdk-tracer)
add_subdirectory(mock-tool)
add_subdirectory(test-hip-app)
add_subdirectory(simple-hip-app)

# Print build summary
message(STATUS "===========================================")
message(STATUS "ROCProfiler HIP Tracing POC Configuration")
message(STATUS "===========================================")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Components:")
message(STATUS "  - mock-hip-runtime")
message(STATUS "  - mock-sdk-tracer")
message(STATUS "  - mock-tool")
message(STATUS "  - test-hip-app")
message(STATUS "  - simple-hip-app")
message(STATUS "===========================================")
