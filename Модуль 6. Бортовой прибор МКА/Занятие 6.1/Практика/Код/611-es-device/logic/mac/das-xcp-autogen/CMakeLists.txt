# DO NOT CHANGE THIS FILE!
# This is autogen file that builds the ES-DEVICE virtual device XCP DAS

cmake_minimum_required(VERSION 3.14)

project(ant-es-device-das-xcp)

add_library(${PROJECT_NAME} STATIC)

target_sources(${PROJECT_NAME} PRIVATE
    "${PROJECT_SOURCE_DIR}/src/es-device-das-xcp.cpp"
)

target_include_directories(${PROJECT_NAME} PUBLIC
    "${PROJECT_SOURCE_DIR}/include"
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    ant-es-device-dpi
    ant-es-vd-dpi
    ant-elog-vd-dpi
    ant-xcp-server
)
