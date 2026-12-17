cmake_minimum_required(VERSION 3.24)

set(PICO_BOARD pico)
include(pico_sdk_import.cmake)
project(611_es_device C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

pico_sdk_init()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(ANT_LIB "${CMAKE_CURRENT_SOURCE_DIR}/ant-lib")
include(${ANT_LIB}/cmake/ant-lib.cmake)

add_subdirectory(../libs/interfaces interfaces)
add_subdirectory(../libs/bme280-driver bme280-driver)
add_subdirectory(../libs/ili9341 ili9341)
add_subdirectory(../libs/display display)

add_subdirectory(interface)
add_subdirectory(platform)
add_subdirectory(middleware)
add_subdirectory(logic)
add_subdirectory(ant-lib)

add_executable(${PROJECT_NAME} main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE es-platform es-pico-middleware es-logic pico_stdlib)
target_compile_definitions(${PROJECT_NAME} PRIVATE PICO_STDIO_USB_STDOUT_TIMEOUT_US=10000)
pico_enable_stdio_usb(${PROJECT_NAME} 1)
pico_enable_stdio_uart(${PROJECT_NAME} 0)
pico_add_extra_outputs(${PROJECT_NAME})
