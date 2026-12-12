add_executable(execution-smoke-tests execution.cpp functions.cpp diagnostics.cpp)
target_include_directories(execution-smoke-tests PRIVATE ../src)
target_link_libraries(execution-smoke-tests
    PRIVATE lama-execution lama-stdlib lama-runtime lama-verification GTest::gtest_main
)
gtest_discover_tests(execution-smoke-tests PROPERTIES LABELS execution TIMEOUT 10)

add_executable(execution-gc-tests gc.cpp fake_runtime.cpp)
target_include_directories(execution-gc-tests PRIVATE ../src "${LAMA_RUNTIME_SOURCE_DIR}")
target_link_libraries(execution-gc-tests PRIVATE lama-execution lama-verification GTest::gtest_main)
gtest_discover_tests(execution-gc-tests PROPERTIES LABELS execution TIMEOUT 10)
