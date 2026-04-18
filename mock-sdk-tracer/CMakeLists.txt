add_library(mock-sdk-tracer SHARED
    mock_sdk_tracer.cpp
    mock_sdk_tracer.h)

target_include_directories(mock-sdk-tracer
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Note: mock-sdk-tracer is loaded dynamically, so no link to rocprofiler-register needed
# It exports rocprofiler_set_api_table() which is called by rocprofiler-register

set_target_properties(mock-sdk-tracer PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    WINDOWS_EXPORT_ALL_SYMBOLS OFF)

message(STATUS "Configured mock-sdk-tracer library")
