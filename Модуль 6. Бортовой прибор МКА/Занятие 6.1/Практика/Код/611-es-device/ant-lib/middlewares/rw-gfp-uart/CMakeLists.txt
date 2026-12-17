cmake_minimum_required(VERSION 3.14)

project(ant-rw-gfp-uart)

add_library(${PROJECT_NAME} STATIC)

target_sources(${PROJECT_NAME} PUBLIC
"${PROJECT_SOURCE_DIR}/src/rw-gfp-uart.cpp"
)

target_include_directories(${PROJECT_NAME} PUBLIC 
    "${PROJECT_SOURCE_DIR}/include"
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    ant-mif
    ant-pif
    ant-macros
    ant-elog
    ant-gfp
)
