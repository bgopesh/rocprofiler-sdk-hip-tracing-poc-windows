add_executable(test-hip-app test_hip_app.cpp)

target_link_libraries(test-hip-app
    PRIVATE mock-hip-runtime
    PRIVATE mock-tool)

set_target_properties(test-hip-app PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON)

# Post-build: Copy DLLs to test app directory (Windows)
if(WIN32)
    add_custom_command(TARGET test-hip-app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "Copying DLLs to test application directory..."
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:mock-hip-runtime>
            $<TARGET_FILE:mock-sdk-tracer>
            $<TARGET_FILE:mock-tool>
            $<TARGET_FILE_DIR:test-hip-app>
        COMMENT "Copying DLL dependencies for test-hip-app"
    )

    # Also copy rocprofiler-register.dll if available
    if(TARGET rocprofiler-register::rocprofiler-register)
        add_custom_command(TARGET test-hip-app POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:rocprofiler-register::rocprofiler-register>
                $<TARGET_FILE_DIR:test-hip-app>
            COMMENT "Copying rocprofiler-register.dll"
        )
    endif()
endif()

message(STATUS "Configured test-hip-app executable")
