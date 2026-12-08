add_library(pif INTERFACE)
target_include_directories(pif INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")

add_library(mif INTERFACE)
target_include_directories(mif INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
