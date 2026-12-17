cmake_minimum_required(VERSION 3.14)

project(ant-crc)

set(CRC32_MPEG2 ant-crc32-mpeg2)
add_library(${CRC32_MPEG2} STATIC)
target_sources(${CRC32_MPEG2} PUBLIC "${PROJECT_SOURCE_DIR}/src/crc32-mpeg2.cpp")
target_include_directories(${CRC32_MPEG2} PUBLIC "${PROJECT_SOURCE_DIR}/include")

set(CRC16_CCITT ant-crc16-ccitt)
add_library(${CRC16_CCITT} STATIC)
target_sources(${CRC16_CCITT} PUBLIC "${PROJECT_SOURCE_DIR}/src/crc16-ccitt.cpp")
target_include_directories(${CRC16_CCITT} PUBLIC "${PROJECT_SOURCE_DIR}/include")
