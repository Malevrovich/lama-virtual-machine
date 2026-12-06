add_executable(bytecode-translator-tests prepare_modules.cpp)
target_link_libraries(bytecode-translator-tests PRIVATE
    lama-bytecode-translator lama-distribution-bytecode-test-support lama-execution lama-runtime GTest::gtest_main
)
gtest_discover_tests(bytecode-translator-tests PROPERTIES LABELS bytecode-translator)
