set(dune_workspace --root "${LAMA_CORPUS_DIR}/examples" --build-dir "${CMAKE_CURRENT_BINARY_DIR}/cram")

set(dumper_env "${CMAKE_COMMAND}" -E env
    "DUMPER=$<TARGET_FILE:bytecode-dumper>"
    "BYTECODE_DIR=${LAMA_TEST_BYTECODE_DIR}"
)
add_test(NAME dumper-corpus
    COMMAND ${dumper_env} python3 "${CMAKE_CURRENT_SOURCE_DIR}/test_dumper.py" -v
)

# The dumper and its bytecode inputs are built outside Dune. Always run the snapshots against the current files.
add_test(NAME dumper-golden
    COMMAND ${dumper_env} dune runtest ${dune_workspace} --force
)
set_tests_properties(dumper-corpus dumper-golden PROPERTIES FIXTURES_REQUIRED lama_bytecode)

add_custom_target(update-goldens
    COMMAND dune promote ${dune_workspace}
    VERBATIM
)

add_executable(dumper-unit-tests jumps.cpp malformed_module.cpp)
target_link_libraries(dumper-unit-tests PRIVATE
    lama-bytecode-dumper
    lama-bytecode-loader-test-support
    lama-distribution-bytecode-test-support
    GTest::gtest_main
)
gtest_discover_tests(dumper-unit-tests PROPERTIES
    LABELS dumper
    FIXTURES_REQUIRED lama_bytecode
    ENVIRONMENT "LAMA_TEST_BYTECODE_DIR=${LAMA_TEST_BYTECODE_DIR}"
)
