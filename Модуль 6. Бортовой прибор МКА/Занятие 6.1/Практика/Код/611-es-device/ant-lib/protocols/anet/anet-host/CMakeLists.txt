cmake_minimum_required(VERSION 3.14)

project(ant-anet-host LANGUAGES C CXX)

add_library(${PROJECT_NAME} STATIC)

target_sources(${PROJECT_NAME} PUBLIC
    "${PROJECT_SOURCE_DIR}/src/anet-host.cpp"
    "${PROJECT_SOURCE_DIR}/src/anet-sock.cpp"
)

target_include_directories(${PROJECT_NAME} PUBLIC "${PROJECT_SOURCE_DIR}/include")

target_link_libraries(${PROJECT_NAME} PUBLIC
    ant-anet-n
    ant-anet-t
    ant-queue-atomic-flex
    ant-mif
    ant-elog
)
