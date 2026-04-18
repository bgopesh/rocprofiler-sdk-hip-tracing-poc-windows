add_library(mock-tool SHARED mock_tool.cpp)

set_target_properties(mock-tool PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    WINDOWS_EXPORT_ALL_SYMBOLS OFF)
