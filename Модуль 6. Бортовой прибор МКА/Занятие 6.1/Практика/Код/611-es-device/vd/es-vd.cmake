include_guard(GLOBAL)

set(ES_VD_DIR "${CMAKE_CURRENT_LIST_DIR}" CACHE INTERNAL "es-fw: es-vd description")

find_package(Python3 3.8 COMPONENTS Interpreter REQUIRED)

execute_process(
    COMMAND "${Python3_EXECUTABLE}" -X utf8 "${ANT_VD_DIR}/main.py" "${ES_VD_DIR}/es-vd.json"
            --dpi --docs --lang en
    RESULT_VARIABLE es_vd_rc
    OUTPUT_VARIABLE es_vd_out
    ERROR_VARIABLE es_vd_err
    ENCODING UTF-8)
if(NOT es_vd_rc EQUAL 0)
    message(FATAL_ERROR "es-vd: generating from ${ES_VD_DIR}/es-vd.json failed\n${es_vd_out}${es_vd_err}")
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ES_VD_DIR}/es-vd.json")

if(NOT TARGET ant-es-vd-dpi)
    add_subdirectory("${ES_VD_DIR}/vd-dpi-autogen" "${CMAKE_BINARY_DIR}/es-vd-dpi" EXCLUDE_FROM_ALL)
endif()
