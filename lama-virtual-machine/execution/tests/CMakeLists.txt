add_executable(execution-unit-tests
    operations/operation_registry.cpp
    operations/core_operations.cpp
    code/code_publication.cpp
    code/instruction_encoding.cpp
    verification/function_verifier.cpp
    value.cpp
    vm/vm.cpp
)
target_include_directories(execution-unit-tests PRIVATE ../src ../../../Lama/runtime)
target_link_libraries(execution-unit-tests PRIVATE lama-execution lama-binary-io GTest::gtest_main)
gtest_discover_tests(execution-unit-tests PROPERTIES LABELS execution)
