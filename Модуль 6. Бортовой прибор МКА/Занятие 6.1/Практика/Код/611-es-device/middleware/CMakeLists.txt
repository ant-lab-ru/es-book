cmake_minimum_required(VERSION 3.14)

project(es-pico-middleware)

add_library(${PROJECT_NAME} STATIC)

target_sources(${PROJECT_NAME} PRIVATE
    "${PROJECT_SOURCE_DIR}/src/es-middleware.cpp"
    "${PROJECT_SOURCE_DIR}/src/es-screen.cpp"
    "${PROJECT_SOURCE_DIR}/src/pico-time.cpp"
    "${PROJECT_SOURCE_DIR}/src/gfp-logger.cpp"
)

target_include_directories(${PROJECT_NAME} PUBLIC
    "${PROJECT_SOURCE_DIR}/include"
)

target_link_libraries(${PROJECT_NAME} PUBLIC
    es-mif
    es-pif
    ant-mif
    ant-pif
    ant-elog
    ant-anet-host
    ant-anet-ni-rw
    ant-rw-gfp-uart
    ant-queue-flex
    bme280_driver
    ili9341
    display
)
