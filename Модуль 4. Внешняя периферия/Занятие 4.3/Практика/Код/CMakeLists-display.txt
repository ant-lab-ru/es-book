add_library(display STATIC src/display.c)
target_link_libraries(display PUBLIC mif)
target_include_directories(display PUBLIC include)
