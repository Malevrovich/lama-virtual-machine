include(FetchContent)
include(GoogleTest)

set(BUILD_GMOCK OFF)
set(INSTALL_GTEST OFF)
FetchContent_Declare(googletest
    URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.18.0
    URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
)
FetchContent_MakeAvailable(googletest)

get_filename_component(LAMA_CORPUS_DIR "${CMAKE_CURRENT_LIST_DIR}/../corpus" ABSOLUTE)
set(LAMA_TEST_BYTECODE_DIR "${PROJECT_BINARY_DIR}/test-data/bytecode")
add_test(NAME prepare-lama-bytecode
    COMMAND bash "${LAMA_CORPUS_DIR}/prepare-bytecode.sh"
        "${LAMA_CORPUS_DIR}" "${LAMA_TEST_BYTECODE_DIR}"
)
set_tests_properties(prepare-lama-bytecode PROPERTIES FIXTURES_SETUP lama_bytecode)

function(add_lama_golden_tests name suffix executable)
    set(examples "${LAMA_CORPUS_DIR}/examples")
    file(GLOB_RECURSE snapshots CONFIGURE_DEPENDS
        RELATIVE "${examples}" "${examples}/*.${suffix}.t"
    )
    if(NOT snapshots)
        message(FATAL_ERROR "No *.${suffix}.t snapshots in ${examples}")
    endif()

    set(dune_workspace --root "${examples}" --build-dir "${CMAKE_CURRENT_BINARY_DIR}/cram")
    # The executables and bytecode files are built outside Dune.
    add_test(NAME "${name}"
        COMMAND "${CMAKE_COMMAND}" -E env "${executable}"
            "BYTECODE_DIR=${LAMA_TEST_BYTECODE_DIR}"
            dune runtest ${dune_workspace} --force ${snapshots}
        WORKING_DIRECTORY "${examples}"
    )
    set_tests_properties("${name}" PROPERTIES FIXTURES_REQUIRED lama_bytecode)

    add_custom_target(update-goldens
        COMMAND dune promote ${dune_workspace}
        WORKING_DIRECTORY "${examples}"
        VERBATIM
    )
endfunction()
