add_executable(simple-hip-app simple_hip_app.cpp)

# Link to mock-hip-runtime (provides HIP APIs)
target_link_libraries(simple-hip-app
    PRIVATE mock-hip-runtime)

set_target_properties(simple-hip-app PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON)

# Post-build: Copy DLLs to simple-hip-app directory (Windows)
if(WIN32)
    add_custom_command(TARGET simple-hip-app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "Copying DLLs for simple-hip-app..."
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:mock-hip-runtime>
            $<TARGET_FILE:mock-sdk-tracer>
            $<TARGET_FILE_DIR:simple-hip-app>
        COMMENT "Copying DLL dependencies for simple-hip-app"
    )

    # Also copy rocprofiler-register.dll if available
    if(TARGET rocprofiler-register::rocprofiler-register)
        add_custom_command(TARGET simple-hip-app POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:rocprofiler-register::rocprofiler-register>
                $<TARGET_FILE_DIR:simple-hip-app>
            COMMENT "Copying rocprofiler-register.dll for simple-hip-app"
        )
    endif()
endif()

message(STATUS "Configured simple-hip-app executable")
