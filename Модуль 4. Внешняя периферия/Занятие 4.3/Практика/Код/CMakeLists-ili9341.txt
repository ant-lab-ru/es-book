add_library(ili9341_bus STATIC src/ili9341-bus.c)
target_link_libraries(ili9341_bus PUBLIC pif)
target_include_directories(ili9341_bus PUBLIC include)

add_library(ili9341 STATIC src/ili9341-driver.c)
target_link_libraries(ili9341 PUBLIC ili9341_bus mif)
target_include_directories(ili9341 PUBLIC include)
