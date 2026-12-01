add_library(lama-distribution-bytecode-test-support INTERFACE)
target_include_directories(lama-distribution-bytecode-test-support INTERFACE support)
target_link_libraries(lama-distribution-bytecode-test-support INTERFACE lama-distribution-bytecode lama-binary-io)

add_executable(distribution-bytecode-unit-tests decoder.cpp)
target_link_libraries(distribution-bytecode-unit-tests PRIVATE
    lama-distribution-bytecode-test-support GTest::gtest_main
)
gtest_discover_tests(distribution-bytecode-unit-tests PROPERTIES LABELS distribution-bytecode)
