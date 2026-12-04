add_executable(execution-smoke-tests execution.cpp functions.cpp gc.cpp)
target_include_directories(execution-smoke-tests PRIVATE ../src "${LAMA_RUNTIME_SOURCE_DIR}")
target_link_libraries(execution-smoke-tests PRIVATE lama-execution lama-runtime GTest::gtest_main)
gtest_discover_tests(execution-smoke-tests PROPERTIES LABELS execution TIMEOUT 10)
