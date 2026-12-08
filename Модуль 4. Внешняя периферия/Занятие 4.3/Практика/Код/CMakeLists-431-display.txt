cmake_minimum_required(VERSION 3.15)

set(PICO_BOARD pico)
include(pico_sdk_import.cmake)
project(431_display C CXX ASM)
pico_sdk_init()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_compile_options(-Wall -Wextra)
add_compile_definitions(PICO_STDIO_USB_STDOUT_TIMEOUT_US=10000)
add_subdirectory(../libs/interfaces interfaces)
add_subdirectory(../libs/stdio-text-protocol stdio-text-protocol)
add_subdirectory(../libs/api api)
add_subdirectory(../libs/ili9341 ili9341)

add_library(platform STATIC platform/platform.c)
target_include_directories(platform PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(platform PUBLIC pif pico_stdlib PRIVATE hardware_spi)

add_library(middleware STATIC middleware/middleware.c)
target_include_directories(middleware PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(middleware PUBLIC ili9341)

add_executable(${PROJECT_NAME} main.c api-callbacks.c api-parser/api-parser.c)
target_link_libraries(${PROJECT_NAME} PRIVATE api middleware platform)
pico_enable_stdio_usb(${PROJECT_NAME} 1)
pico_enable_stdio_uart(${PROJECT_NAME} 0)
pico_add_extra_outputs(${PROJECT_NAME})
