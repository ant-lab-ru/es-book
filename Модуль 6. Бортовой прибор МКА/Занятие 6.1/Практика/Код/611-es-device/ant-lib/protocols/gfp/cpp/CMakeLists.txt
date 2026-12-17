cmake_minimum_required(VERSION 3.14)

project(ant-gfp)

add_library(${PROJECT_NAME} STATIC)
target_sources(${PROJECT_NAME} PUBLIC "${PROJECT_SOURCE_DIR}/src/gfp.cpp")
target_include_directories(${PROJECT_NAME} PUBLIC "${PROJECT_SOURCE_DIR}/include")
target_link_libraries(${PROJECT_NAME} PUBLIC
    ant-macros
    ant-elog
    ant-crc16-ccitt
    ant-crc32-mpeg2
    ant-queue-flex
)
