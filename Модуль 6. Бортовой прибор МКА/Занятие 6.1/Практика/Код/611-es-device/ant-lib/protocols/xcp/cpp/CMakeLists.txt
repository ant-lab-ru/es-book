cmake_minimum_required(VERSION 3.14)

project(ant-xcp)

set(UTILS ant-xcp-utils)
add_library(${UTILS} STATIC)
target_sources(${UTILS} PRIVATE "${PROJECT_SOURCE_DIR}/src/xcp-utils.cpp")
target_include_directories(${UTILS} PUBLIC "${PROJECT_SOURCE_DIR}/include")
target_link_libraries(${UTILS} PUBLIC
    ant-mif
    ant-dpi
    ant-elog
)

set(SERVER ant-xcp-server)
add_library(${SERVER} STATIC)
target_sources(${SERVER} PUBLIC
    "${PROJECT_SOURCE_DIR}/src/xcp-server.cpp"
    "${PROJECT_SOURCE_DIR}/src/xcp-telemetry.cpp"
)
target_include_directories(${SERVER} PUBLIC "${PROJECT_SOURCE_DIR}/include")
target_link_libraries(${SERVER} PUBLIC
    ${UTILS}
    ant-mif
    ant-macros
    ant-elog
)
