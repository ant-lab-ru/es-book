cmake_minimum_required(VERSION 3.15)

project(ant-lib LANGUAGES C CXX)

set(ANT_LIB_DIRS
    interfaces/middleware-interfaces
    interfaces/platform-interfaces
    utils/types
    utils/macros
    utils/std
    utils/crc
    utils/queue
    utils/elog
    protocols/anet/anet-interfaces
    protocols/anet/anet-n
    protocols/anet/anet-ni-rw
    protocols/anet/anet-t
    protocols/anet/anet-host
    protocols/gfp/cpp
    protocols/xcp/cpp
    middlewares/rw-gfp-uart
    services/vd/dpi
    services/vd/devices/elog/vd-dpi-autogen
    services/des
    services/mac
)

foreach(dir ${ANT_LIB_DIRS})
    add_subdirectory(${dir} EXCLUDE_FROM_ALL)
endforeach()
