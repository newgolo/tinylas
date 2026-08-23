cmake_minimum_required(VERSION 3.10)
project(tinylas VERSION 1.0.0)

# 设置工作空间根目录
set(XPROJECT_ROOT $ENV{XPROJECT_ROOT})
if (XPROJECT_ROOT)
    message("==>Workspace Path: ${XPROJECT_ROOT}")
else()
    message(FATAL_ERROR "environment variable XPROJECT_ROOT not set!")
endif()
# 指定编译平台
set(XBUILD_PLATFORM $ENV{XBUILD_PLATFORM})

# 指定编译方式
# set(CMAKE_BUILD_TYPE "Debug")  # Debug,Release,RelWithDebInfo,MinSizeRel
set(CMAKE_BUILD_TYPE "RelWithDebInfo")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_BUILD_PARALLEL_LEVEL 8)  # 设置并行编译线程数(CMAKE3.12 above)

# tinylas 库编译参数
set(XBUILD_ENABLE 1)           # 非catkin/ROS 的 xbuild 编译模式
set(XBUILD_TEST 1)             # 是否编译测试程序
set(LIB_BUILD_TYPE STATIC)     # tinylas 库类型: STATIC / SHARED
set(REQUIRED_CMAKE_VERSION 3.10)

# 输出目录
set(BUILD_OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/xbuild/${XBUILD_PLATFORM})
set(BUILD_PATH ${BUILD_OUTPUT}/build)
set(INSTALL_PATH ${BUILD_OUTPUT}/install)
set(INSTALL_BIN_PATH ${INSTALL_PATH}/bin)
set(INSTALL_LIB_PATH ${INSTALL_PATH}/lib)
set(INSTALL_INC_PATH ${INSTALL_PATH}/include)

include(cmake/common.cmake)

add_subdirectory(sources)
