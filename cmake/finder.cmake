###########################################################
# finder_package 用法(手动查找软件包)
# 
# finder_package(PKG Foo MANUAL
#   INCS aaa bbb
#   LIBS ccc ddd
# ) 
# ## finder_package(PKG Foo) == find_package(Foo REQUIRED)
# 
# log_info("Foo_INCS:${Foo_INCS}")
# log_info("Foo_LIBS:${Foo_LIBS}")
###########################################################

function(finder_package)
    set(options MANUAL)
    set(oneValueArgs PKG VER)
    set(multiValueArgs INCS LIBS)
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
    if (ARG_MANUAL)
        set(${ARG_PKG}_INCS ${ARG_INCS} PARENT_SCOPE)
        set(${ARG_PKG}_LIBS ${ARG_LIBS} PARENT_SCOPE)
    else()
        find_package(${ARG_PKG} ${ARG_VER} REQUIRED)
        if(${${ARG_PKG}_FOUND})
            if(NOT "${${ARG_PKG}_INCLUDE_DIRS}" STREQUAL "")
                set(${ARG_PKG}_INCS ${${ARG_PKG}_INCLUDE_DIRS} PARENT_SCOPE)
            endif()
            if(NOT "${${ARG_PKG}_LIBRARIES}" STREQUAL "")
                set(${ARG_PKG}_LIBS ${${ARG_PKG}_LIBRARIES} PARENT_SCOPE)
            endif()
        endif()
    endif()
endfunction()
