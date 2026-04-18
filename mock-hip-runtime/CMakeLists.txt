add_library(mock-hip-runtime SHARED
    mock_hip.cpp
    mock_hip.h)

target_include_directories(mock-hip-runtime
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${rocprofiler-register_INCLUDE_DIRS})

target_link_libraries(mock-hip-runtime
    PRIVATE rocprofiler-register::rocprofiler-register)

set_target_properties(mock-hip-runtime PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    WINDOWS_EXPORT_ALL_SYMBOLS OFF)

message(STATUS "Configured mock-hip-runtime library")
