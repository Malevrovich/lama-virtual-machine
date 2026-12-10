add_executable(bytecode-translator-smoke-tests smoke.cpp)
target_link_libraries(bytecode-translator-smoke-tests PRIVATE
    lama-bytecode-translator lama-execution lama-stdlib lama-runtime lama-verification
    lama-distribution-bytecode-test-support GTest::gtest_main
)
gtest_discover_tests(bytecode-translator-smoke-tests PROPERTIES LABELS bytecode-translator)
