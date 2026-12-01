add_executable(binary-io-unit-tests bytes.cpp)
target_link_libraries(binary-io-unit-tests PRIVATE lama-binary-io GTest::gtest_main)
gtest_discover_tests(binary-io-unit-tests PROPERTIES LABELS binary-io)
