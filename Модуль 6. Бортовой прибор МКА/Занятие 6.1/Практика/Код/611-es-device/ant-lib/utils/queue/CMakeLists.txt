cmake_minimum_required(VERSION 3.14)

project(ant-queue)

set(QUEUE_FLEX ant-queue-flex)
add_library(${QUEUE_FLEX} STATIC)
target_sources(${QUEUE_FLEX} PUBLIC "${PROJECT_SOURCE_DIR}/src/queue-flex.cpp")
target_include_directories(${QUEUE_FLEX} PUBLIC "${PROJECT_SOURCE_DIR}/include")
target_link_libraries(${QUEUE_FLEX} PUBLIC ant-macros)

set(QUEUE_ATOMIC_FLEX ant-queue-atomic-flex)
add_library(${QUEUE_ATOMIC_FLEX} STATIC)
target_sources(${QUEUE_ATOMIC_FLEX} PUBLIC "${PROJECT_SOURCE_DIR}/src/queue-atomic-flex.cpp")
target_include_directories(${QUEUE_ATOMIC_FLEX} PUBLIC "${PROJECT_SOURCE_DIR}/include")
