add_executable(execution-unit-tests
    operations/operation_registry.cpp
    code/code_publication.cpp
)
target_link_libraries(execution-unit-tests PRIVATE lama-execution GTest::gtest_main)
gtest_discover_tests(execution-unit-tests PROPERTIES LABELS execution)
