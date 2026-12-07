add_lama_golden_tests(vm-golden vm "LAMA_VM=$<TARGET_FILE:lama-virtual-machine>")

add_executable(vm-bytecode-tests bytecode_execution.cpp)
target_include_directories(vm-bytecode-tests PRIVATE ../cli/src)
target_link_libraries(vm-bytecode-tests PRIVATE
    lama-bytecode-loader-test-support lama-distribution-bytecode-test-support GTest::gtest_main
)
add_dependencies(vm-bytecode-tests lama-virtual-machine)

set(vm_test_command "${CMAKE_COMMAND}" -E env
    "LAMA_VM=$<TARGET_FILE:lama-virtual-machine>"
    "LAMA_TEST_BYTECODE_DIR=${LAMA_TEST_BYTECODE_DIR}"
    "$<TARGET_FILE:vm-bytecode-tests>"
)
add_test(NAME vm-valid-bytecode COMMAND ${vm_test_command} "--gtest_filter=ValidBytecodeTest.*")
add_test(NAME vm-invalid-bytecode COMMAND ${vm_test_command} "--gtest_filter=InvalidBytecodeTest.*:CliDiagnostics.*")
set_tests_properties(vm-valid-bytecode vm-invalid-bytecode PROPERTIES FIXTURES_REQUIRED lama_bytecode TIMEOUT 20)
set_tests_properties(vm-valid-bytecode PROPERTIES LABELS valid)
set_tests_properties(vm-invalid-bytecode PROPERTIES LABELS invalid)
