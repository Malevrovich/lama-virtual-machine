add_executable(bytecode-unit-tests jumps.cpp)
target_include_directories(bytecode-unit-tests PRIVATE ../src)
target_link_libraries(bytecode-unit-tests PRIVATE lama-bytecode GTest::gtest_main)
set_target_properties(bytecode-unit-tests PROPERTIES CXX_EXTENSIONS NO)
gtest_discover_tests(bytecode-unit-tests PROPERTIES LABELS bytecode)

add_executable(bytecode-file-tests roundtrip.cpp malformed_module.cpp)
target_include_directories(bytecode-file-tests PRIVATE ../src)
target_link_libraries(bytecode-file-tests PRIVATE lama-bytecode GTest::gtest_main)
set_target_properties(bytecode-file-tests PROPERTIES CXX_EXTENSIONS NO)
gtest_discover_tests(bytecode-file-tests PROPERTIES
    LABELS bytecode
    FIXTURES_REQUIRED lama_bytecode
    ENVIRONMENT "LAMA_TEST_BYTECODE_DIR=${LAMA_TEST_BYTECODE_DIR}"
)
