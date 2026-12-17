# The way into what ant-lib can do for a build.
#
#     set(ANT_LIB ".../ant-lib")
#     include(${ANT_LIB}/cmake/ant-lib.cmake)
#
# Every module next to this one is picked up, so a project says once that it
# uses ant-lib and never again learns which file a function came from.

file(GLOB ANT_LIB_CMAKE_MODULES "${CMAKE_CURRENT_LIST_DIR}/*.cmake")
list(REMOVE_ITEM ANT_LIB_CMAKE_MODULES "${CMAKE_CURRENT_LIST_FILE}")
list(SORT ANT_LIB_CMAKE_MODULES)

foreach(ant_lib_module ${ANT_LIB_CMAKE_MODULES})
    include("${ant_lib_module}")
endforeach()

unset(ant_lib_module)
