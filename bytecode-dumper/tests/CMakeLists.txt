find_program(DUNE_EXECUTABLE NAMES dune)
if(NOT DUNE_EXECUTABLE)
    message(FATAL_ERROR "Dune is required for the dumper tests. Use the Lama devcontainer or configure with BUILD_TESTING=OFF.")
endif()

set(dune_workspace --root "${LAMA_CORPUS_DIR}/examples" --build-dir "${CMAKE_CURRENT_BINARY_DIR}/cram")

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(dumper_env "${CMAKE_COMMAND}" -E env
    "DUMPER=$<TARGET_FILE:bytecode-dumper>"
    "BYTECODE_DIR=${LAMA_TEST_BYTECODE_DIR}"
)
add_test(NAME dumper-corpus
    COMMAND ${dumper_env} "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_dumper.py" -v
)

# The dumper and its bytecode inputs are built outside Dune. Always run the snapshots against the current files.
add_test(NAME dumper-golden
    COMMAND ${dumper_env} "${DUNE_EXECUTABLE}" runtest ${dune_workspace} --force
)
set_tests_properties(dumper-corpus dumper-golden PROPERTIES FIXTURES_REQUIRED lama_bytecode)

add_custom_target(update-goldens
    COMMAND "${DUNE_EXECUTABLE}" promote ${dune_workspace}
    VERBATIM
)
