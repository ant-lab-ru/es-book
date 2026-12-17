cmake_minimum_required(VERSION 3.14)

project(ant-elog)

add_library(${PROJECT_NAME} STATIC)
target_sources(${PROJECT_NAME} PUBLIC
    src/elog.cpp
    src/elog-timelog.cpp
    src/elog-countlog.cpp
)
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_link_libraries(${PROJECT_NAME} PUBLIC ant-pif)

set(ELOG_DPI_IMPL_NAME ${PROJECT_NAME}-dpi-impl)
add_library(${ELOG_DPI_IMPL_NAME} STATIC)
target_sources(${ELOG_DPI_IMPL_NAME} PRIVATE "${PROJECT_SOURCE_DIR}/das/src/elog-dpi-impl.cpp")
target_include_directories(${ELOG_DPI_IMPL_NAME} PUBLIC das/include)
target_link_libraries(${ELOG_DPI_IMPL_NAME} PUBLIC
    ${PROJECT_NAME}
    ant-elog-vd-dpi
)
