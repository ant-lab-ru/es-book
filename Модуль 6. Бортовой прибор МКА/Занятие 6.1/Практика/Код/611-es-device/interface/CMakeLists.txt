cmake_minimum_required(VERSION 3.14)

project(es-interfaces)

add_library(es-mif INTERFACE)
target_sources(es-mif INTERFACE es-mif.h)
target_include_directories(es-mif INTERFACE .)
target_link_libraries(es-mif INTERFACE ant-mif)

add_library(es-pif INTERFACE)
target_sources(es-pif INTERFACE es-pif.h)
target_include_directories(es-pif INTERFACE .)
target_link_libraries(es-pif INTERFACE ant-pif pif)
