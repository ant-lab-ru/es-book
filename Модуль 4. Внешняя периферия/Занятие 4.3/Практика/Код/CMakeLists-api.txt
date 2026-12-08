add_library(api STATIC src/api.c)
target_include_directories(api PUBLIC include)
target_link_libraries(api PUBLIC stdio_text_protocol)
