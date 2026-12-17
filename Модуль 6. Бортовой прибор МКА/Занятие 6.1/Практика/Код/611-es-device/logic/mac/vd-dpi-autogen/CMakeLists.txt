# DO NOT CHANGE THIS FILE!
# This is autogen file that builds the ES-DEVICE virtual device interface

cmake_minimum_required(VERSION 3.14)

project(ant-es-device-dpi)

add_library(${PROJECT_NAME} STATIC)

target_sources(${PROJECT_NAME} PRIVATE
    "${PROJECT_SOURCE_DIR}/src/es-device-dpi.cpp"
)

target_include_directories(${PROJECT_NAME} PUBLIC
    "${PROJECT_SOURCE_DIR}/include"
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    ant-dpi
    ant-es-vd-dpi
    ant-elog-vd-dpi
)
