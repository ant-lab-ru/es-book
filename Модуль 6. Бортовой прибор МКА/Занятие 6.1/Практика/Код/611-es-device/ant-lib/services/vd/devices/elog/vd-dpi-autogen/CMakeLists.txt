# DO NOT CHANGE THIS FILE!
# This is autogen file that builds the ELOG-VD virtual device interface

cmake_minimum_required(VERSION 3.14)

project(ant-elog-vd-dpi)

add_library(${PROJECT_NAME} STATIC)

target_sources(${PROJECT_NAME} PRIVATE
    "${PROJECT_SOURCE_DIR}/src/elog-vd-dpi.cpp"
)

target_include_directories(${PROJECT_NAME} PUBLIC
    "${PROJECT_SOURCE_DIR}/include"
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    ant-dpi
)
