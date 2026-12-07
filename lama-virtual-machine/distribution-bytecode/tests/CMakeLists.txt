add_subdirectory(support)

add_executable(distribution-bytecode-unit-tests decoder.cpp)
target_link_libraries(distribution-bytecode-unit-tests PRIVATE
    lama-distribution-bytecode-test-support GTest::gtest_main
)
gtest_discover_tests(distribution-bytecode-unit-tests PROPERTIES LABELS distribution-bytecode)
