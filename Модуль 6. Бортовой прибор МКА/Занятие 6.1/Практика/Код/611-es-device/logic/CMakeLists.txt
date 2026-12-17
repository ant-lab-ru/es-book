cmake_minimum_required(VERSION 3.14)

project(es-logic)
add_library(${PROJECT_NAME} STATIC)

include(${PROJECT_SOURCE_DIR}/../vd/es-vd.cmake)

ant_add_dpi_over_das_xcp(${PROJECT_NAME} ${PROJECT_SOURCE_DIR}/mac/es-device.json INCLUDES ../vd)

target_sources(${PROJECT_NAME} PUBLIC
    "${PROJECT_SOURCE_DIR}/es-logic.cpp"
)

target_include_directories(${PROJECT_NAME} PUBLIC
    "${PROJECT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}/mac"
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    ant-elog
    es-mif
    ant-mac
    ant-des
    ant-elog-dpi-impl
)
