# tinylas 仅依赖 appkit,这里直接编译现有 appkit 源码(不修改 appkit 源码)
add_library(appkit STATIC
    appkit/src/async.cpp
    appkit/src/basetype.cpp
    appkit/src/console.cpp
    appkit/src/cppunit.cpp
    appkit/src/datetime.cpp
    appkit/src/fileio.cpp
    appkit/src/strutil.cpp
    appkit/src/tracer.cpp
)
target_include_directories(appkit PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/appkit/inc
)

# 安装 appkit 静态库及头文件(tinylas.h 依赖 appkit 头文件)
install(TARGETS appkit
    ARCHIVE DESTINATION ${INSTALL_LIB_PATH}
)
install(DIRECTORY appkit/inc/appkit
    DESTINATION ${INSTALL_INC_PATH}
    FILES_MATCHING PATTERN "*.h"
)

add_subdirectory(third_party)
add_subdirectory(tinylas)
