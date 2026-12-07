add_subdirectory(support)

add_executable(bytecode-loader-tests roundtrip.cpp malformed_module.cpp module.cpp)
target_link_libraries(bytecode-loader-tests PRIVATE
    lama-bytecode-loader-test-support lama-distribution-bytecode GTest::gtest_main
)
gtest_discover_tests(bytecode-loader-tests PROPERTIES
    LABELS bytecode-loader
    FIXTURES_REQUIRED lama_bytecode
    ENVIRONMENT "LAMA_TEST_BYTECODE_DIR=${LAMA_TEST_BYTECODE_DIR}"
)
