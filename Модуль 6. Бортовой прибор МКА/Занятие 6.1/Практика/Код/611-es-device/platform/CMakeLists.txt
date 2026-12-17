cmake_minimum_required(VERSION 3.14)

project(es-platform-pico)

add_library(es-platform STATIC)

target_sources(es-platform PRIVATE
    "${PROJECT_SOURCE_DIR}/es-platform.cpp"
    "${PROJECT_SOURCE_DIR}/board-pif.cpp"
    "${ANT_LIB}/platforms/rp2040/src/platform-usb-cdc.cpp"
    "${PROJECT_SOURCE_DIR}/pico-tick.cpp"
    "${ANT_LIB}/platforms/rp2040/src/platform-gpio.cpp"
)

target_include_directories(es-platform PUBLIC
    "${PROJECT_SOURCE_DIR}"
    "${ANT_LIB}/platforms/rp2040/include"
)

target_link_libraries(es-platform PUBLIC
    es-pif
    ant-pif
    pico_stdlib
    pico_stdio_usb
    hardware_gpio
    hardware_i2c
    hardware_spi
)
