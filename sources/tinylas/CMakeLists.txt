cmake_minimum_required(VERSION ${REQUIRED_CMAKE_VERSION})
project(tinylas)
printenv_cmake(${PROJECT_NAME})

# 查找依赖库
if(NOT ${XBUILD_ENABLE})
    find_package(catkin REQUIRED
        appkit
    )
    catkin_package(
        INCLUDE_DIRS inc
        LIBRARIES tinylas
        # CATKIN_DEPENDS other_catkin_pkg
        # DEPENDS system_lib
    )
    # 调用catkin_package后再使用CATKIN_PACKAGE_xxx变量
    set(INSTALL_BIN_PATH ${CATKIN_PACKAGE_BIN_DESTINATION})
    set(INSTALL_LIB_PATH ${CATKIN_PACKAGE_LIB_DESTINATION})
    set(INSTALL_INC_PATH ${CATKIN_PACKAGE_INCLUDE_DESTINATION})
    set(INSTALL_SHARE_PATH ${CATKIN_PACKAGE_SHARE_DESTINATION})
    set(BUILD_DEPEND_LIBS ${catkin_LIBRARIES})
    set(BUILD_DEPEND_INCS ${catkin_INCLUDE_DIRS})

    # 安装头文件
    install(DIRECTORY inc/${PROJECT_NAME}/
        DESTINATION ${INSTALL_INC_PATH}
        FILES_MATCHING PATTERN "*.h"
        PATTERN ".svn" EXCLUDE
    )
else()
    set(BUILD_DEPEND_LIBS appkit)
    set(BUILD_DEPEND_INCS )
endif()

include_directories(
    inc
    ${INSTALL_INC_PATH}
)

# 编译tinylas库
add_library(${PROJECT_NAME} ${LIB_BUILD_TYPE}
    src/tinylas.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${BUILD_DEPEND_LIBS}
)

# 编译测试程序
if (${XBUILD_TEST})
    set(TEST_BIN test_las_reader)
    add_executable(${TEST_BIN}
        test/test_las_reader.cpp
    )

    target_link_libraries(${TEST_BIN}
        ${BUILD_DEPEND_LIBS}
        ${PROJECT_NAME}
        dimcli
    )

    # cppunit 单元测试
    set(UNIT_TEST_BIN test_tinylas)
    add_executable(${UNIT_TEST_BIN}
        test/test_tinylas.cpp
    )

    target_link_libraries(${UNIT_TEST_BIN}
        ${BUILD_DEPEND_LIBS}
        ${PROJECT_NAME}
    )

    # 立方体点云写入测试
    set(WRITER_TEST_BIN test_las_writer)
    add_executable(${WRITER_TEST_BIN}
        test/test_las_writer.cpp
    )

    target_link_libraries(${WRITER_TEST_BIN}
        ${BUILD_DEPEND_LIBS}
        ${PROJECT_NAME}
    )
endif()

# 安装目标文件
if (${XBUILD_TEST})
    set(INSTALL_TARGETS ${PROJECT_NAME} ${TEST_BIN} ${UNIT_TEST_BIN}
                       ${WRITER_TEST_BIN})
else()
    set(INSTALL_TARGETS ${PROJECT_NAME})
endif()
install(TARGETS ${INSTALL_TARGETS}
    ARCHIVE DESTINATION ${INSTALL_LIB_PATH}
    LIBRARY DESTINATION ${INSTALL_LIB_PATH}
    RUNTIME DESTINATION ${INSTALL_BIN_PATH}
)

# 安装头文件
install(DIRECTORY
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/tinylas
    DESTINATION ${INSTALL_INC_PATH}
    USE_SOURCE_PERMISSIONS
)
