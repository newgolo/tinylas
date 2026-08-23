# dimcli - C++ 命令行参数解析库(v7.4.0)
# 编译只需 libs/dimcli/cli.h + cli.cpp(参见 dimcli README "Copy source directly into your project")
add_library(dimcli STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/v7.4.0/libs/dimcli/cli.cpp
)
target_include_directories(dimcli PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/v7.4.0/libs
)
set_target_properties(dimcli PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)
