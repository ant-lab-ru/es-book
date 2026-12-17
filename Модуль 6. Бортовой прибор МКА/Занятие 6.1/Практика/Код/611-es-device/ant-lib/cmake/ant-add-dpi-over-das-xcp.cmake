# The one way to put a device on XCP.
#
# A device is described in one JSON file, and everything that follows from that
# description is generated: the interface its logic implements, the server side
# that answers over XCP, and the document a person reads. This says so once, and
# then a project speaks about the device it has instead of about the files that
# describe it.
#
#     include(${ANT_LIB}/cmake/ant-add-dpi-over-das-xcp.cmake)
#     ...
#     ant_add_dpi_over_das_xcp(udm-logic ${PROJECT_SOURCE_DIR}/mac/udm-device.json)
#
# Where included descriptions are looked for, beyond the devices ant-lib keeps.
# A pattern stands for every directory it matches, and a relative one is read
# from the directory of the CMakeLists that calls:
#
#     ... INCLUDES ../common)
#
# The directory of the file that asks is searched first anyway, so this is for
# a description that includes something kept somewhere else.
#
# The target named first is the one the device becomes part of: what came out of
# the generation is linked into it, so that saying which device a logic is comes
# to one line and nothing else.
#
# Generation runs twice on purpose. Once while cmake configures, because the
# add_subdirectory below looks for a CMakeLists.txt that generation is what
# writes; and once before every build, so that a description and the code it
# stands for can never be two different things. Neither run costs anything when
# nothing changed: the generator leaves a file alone when its text is the same.

function(ant_add_dpi_over_das_xcp target description)
    cmake_parse_arguments(PARSE_ARGV 2 arg "" "" "INCLUDES")
    if(arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "ant_add_dpi_over_das_xcp: unexpected argument '${arg_UNPARSED_ARGUMENTS}'. "
            "Everything after the ones named above belongs to INCLUDES.")
    endif()

    if(NOT TARGET ${target})
        message(FATAL_ERROR "ant_add_dpi_over_das_xcp: there is no target ${target}")
    endif()

    # Here and not next to the function: FindPython3 answers with an ordinary
    # variable, which would belong to whatever directory included this file,
    # and a device is described wherever it is described.
    find_package(Python3 3.8 COMPONENTS Interpreter)
    if(NOT Python3_Interpreter_FOUND)
        message(FATAL_ERROR
            "ant_add_dpi_over_das_xcp: no Python 3.8 or newer.\n"
            "The device is generated from its description while cmake configures, so a "
            "python is needed to configure at all.\n"
            "On Windows, note that the Microsoft Store alias named python.exe is not an "
            "interpreter and is not found here: install Python from python.org with "
            "'Add python.exe to PATH', and turn the alias off under "
            "Settings / Apps / App execution aliases.")
    endif()

    get_filename_component(desc_path "${description}" ABSOLUTE)
    if(NOT EXISTS "${desc_path}")
        message(FATAL_ERROR "ant_add_dpi_over_das_xcp: no description at ${desc_path}")
    endif()

    get_filename_component(desc_dir "${desc_path}" DIRECTORY)
    get_filename_component(desc_stem "${desc_path}" NAME_WE)

    # A device is called what its description file is called, whole. This is
    # the same rule the generator follows when it names its libraries, and the
    # two have to arrive at the same word.
    string(TOLOWER "${desc_stem}" device)
    string(REPLACE "_" "-" device "${device}")

    # The devices ant-lib keeps are on the path always: a description that
    # includes one of them says its name and nothing about where it lives.
    set(includes -I "${ANT_VD_DIR}/devices/*")
    foreach(pattern IN LISTS arg_INCLUDES)
        get_filename_component(pattern_path "${pattern}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
        list(APPEND includes -I "${pattern_path}")
    endforeach()

    # The build speaks English. Everything else this module says does, and a
    # message from the generator has to survive whatever codepage a windows
    # console or an IDE output pane happens to read cmake in — English is
    # ascii and survives all of them. Run the generator by hand for the same
    # message in the language the description is written in.
    #
    # -X utf8, and utf-8 read back: a path can still be russian, and on windows
    # python would encode it in the locale codepage while cmake decodes it in
    # the console's.
    set(generate
        "${Python3_EXECUTABLE}" -X utf8 "${ANT_VD_DIR}/main.py" "${desc_path}"
        --dpi --das-xcp --docs
        --lang en
        ${includes})

    execute_process(
        COMMAND ${generate}
        RESULT_VARIABLE generate_rc
        OUTPUT_VARIABLE generate_out
        ERROR_VARIABLE generate_err
        ENCODING UTF-8)
    if(NOT generate_rc EQUAL 0)
        string(REPLACE ";" " " generate_line "${generate}")
        message(FATAL_ERROR
            "ant_add_dpi_over_das_xcp: generating from ${desc_path} failed (code ${generate_rc})\n"
            "${generate_line}\n"
            "${generate_out}${generate_err}")
    endif()

    # An edited description has to reach the build, and generation happens here.
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${desc_path}")

    add_subdirectory("${desc_dir}/vd-dpi-autogen"   "${CMAKE_CURRENT_BINARY_DIR}/${device}-vd-dpi-autogen")
    add_subdirectory("${desc_dir}/das-xcp-autogen"  "${CMAKE_CURRENT_BINARY_DIR}/${device}-das-xcp-autogen")

    set(dpi_target "ant-${device}-dpi")
    set(das_target "ant-${device}-das-xcp")
    foreach(generated ${dpi_target} ${das_target})
        if(NOT TARGET ${generated})
            message(FATAL_ERROR
                "ant_add_dpi_over_das_xcp: the generator did not create the target ${generated}. "
                "The name is derived from the name of the description file (${desc_stem}), "
                "so the two have most likely drifted apart.")
        endif()
    endforeach()

    # Named after the side it generates, so that a project which both answers
    # for a device and talks to one says which of the two it is rebuilding.
    add_custom_target(${device}-das-codegen
        COMMAND ${generate}
        COMMENT "Generating [ DPI, DAS-XCP, DOCS ] of '${desc_stem}.json'"
        VERBATIM)
    add_dependencies(${dpi_target} ${device}-das-codegen)
    add_dependencies(${das_target} ${device}-das-codegen)

    # Only the server, and the interface arrives with it: the server links the
    # interface itself, and publicly, so everything that has to reach whoever
    # links this reaches them anyway. Naming both would put one library on the
    # line twice, which a linker is right to remark on.
    target_link_libraries(${target} PUBLIC ${das_target})
endfunction()
