cmake_minimum_required(VERSION 3.15)
project(bme280_host_tests LANGUAGES C)

enable_testing()

add_subdirectory(../../libs/bme280-driver bme280-driver)

add_executable(test-bme280 ../test-bme280.c bme280-model.c)
target_compile_features(test-bme280 PRIVATE c_std_11)
target_link_libraries(test-bme280 PRIVATE bme280_driver)

foreach(scenario IN ITEMS
    stage-1-init
    stage-1-init-wrong-device
    stage-1-check-id
    stage-1-read-id
    stage-1-read-before-init
    stage-2-write-reg
    stage-2-raw-fresh
    stage-2-raw-io-error
    stage-2-raw-timeout-recovery
    stage-3-init-calibration
    stage-3-measure-compensation
    stage-3-measure-io-error
)
    add_test(NAME bme280-${scenario} COMMAND test-bme280 ${scenario})
    set_tests_properties(bme280-${scenario} PROPERTIES TIMEOUT 10)
endforeach()
