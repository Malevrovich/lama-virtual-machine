add_executable(bytecode-roundtrip roundtrip.cpp)
target_link_libraries(bytecode-roundtrip PRIVATE lama-bytecode GTest::gtest_main)
set_target_properties(bytecode-roundtrip PROPERTIES CXX_EXTENSIONS NO)
gtest_discover_tests(bytecode-roundtrip PROPERTIES
    LABELS bytecode
    FIXTURES_REQUIRED lama_bytecode
    ENVIRONMENT "LAMA_TEST_BYTECODE_DIR=${LAMA_TEST_BYTECODE_DIR}"
)
