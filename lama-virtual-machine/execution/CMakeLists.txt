add_library(lama-execution STATIC
    src/code/code_store.cpp
    src/code/function_body.cpp
    src/code/function_builder.cpp
    src/code/function_table.cpp
    src/code/function_diagnostics.hpp
    src/code/function_traversal.cpp
    src/code/instruction_encoding.hpp
    src/code/source_map.cpp
    src/operations/operation_registry.cpp
    src/operations/operation_validation.hpp
    src/operations/core_operations.cpp
    src/vm/vm.cpp
    src/vm/activation_stack.cpp
    src/values/operand_stack.cpp
    src/values/global_variables.cpp
    src/values/value_storage.cpp
    src/runtime/runtime_abi.hpp
    src/runtime/runtime_context.cpp
    src/runtime/runtime_functions.cpp
    src/verification/function_verifier.cpp
    include/execution/code/code_store.hpp
    include/execution/code/function_body.hpp
    include/execution/code/function_builder.hpp
    include/execution/code/function_table.hpp
    include/execution/code/function_traversal.hpp
    include/execution/code/native_function.hpp
    include/execution/code/source_map.hpp
    include/execution/identifiers.hpp
    include/execution/operations/operation.hpp
    include/execution/operations/impl/operation_catalog.hpp
    include/execution/operations/operation_registry.hpp
    include/execution/operations/core_operations.hpp
    include/execution/runtime/runtime_context.hpp
    include/execution/runtime/runtime_functions.hpp
    include/execution/values/value.hpp
    include/execution/values/value_storage.hpp
    include/execution/values/operand_stack.hpp
    include/execution/values/global_variables.hpp
    include/execution/vm/vm.hpp
    include/execution/vm/activation_stack.hpp
    include/execution/verification/function_verifier.hpp
)
target_include_directories(lama-execution PUBLIC include)
target_include_directories(lama-execution PRIVATE src)
target_include_directories(lama-execution SYSTEM PRIVATE "${LAMA_RUNTIME_SOURCE_DIR}")
target_link_libraries(lama-execution PUBLIC lama-binary-io)
target_compile_features(lama-execution PUBLIC cxx_std_20)
