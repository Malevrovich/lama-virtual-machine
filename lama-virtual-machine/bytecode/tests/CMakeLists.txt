add_library(lama-bytecode-test-support STATIC
    support/binary_writer.cpp
    support/bytecode_file_writer.cpp
)
target_include_directories(lama-bytecode-test-support PUBLIC support ../src)
target_link_libraries(lama-bytecode-test-support PUBLIC lama-bytecode)
set_target_properties(lama-bytecode-test-support PROPERTIES CXX_EXTENSIONS NO)

add_executable(bytecode-unit-tests decoder.cpp)
target_include_directories(bytecode-unit-tests PRIVATE support ../src)
target_link_libraries(bytecode-unit-tests PRIVATE lama-bytecode GTest::gtest_main)
set_target_properties(bytecode-unit-tests PROPERTIES CXX_EXTENSIONS NO)
gtest_discover_tests(bytecode-unit-tests PROPERTIES LABELS bytecode)

add_executable(bytecode-file-tests roundtrip.cpp malformed_module.cpp module.cpp)
target_link_libraries(bytecode-file-tests PRIVATE lama-bytecode-test-support GTest::gtest_main)
set_target_properties(bytecode-file-tests PROPERTIES CXX_EXTENSIONS NO)
gtest_discover_tests(bytecode-file-tests PROPERTIES
    LABELS bytecode
    FIXTURES_REQUIRED lama_bytecode
    ENVIRONMENT "LAMA_TEST_BYTECODE_DIR=${LAMA_TEST_BYTECODE_DIR}"
)
