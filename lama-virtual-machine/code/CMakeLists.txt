add_library(lama-code STATIC
    src/functions/function_body.cpp
    src/functions/function_builder.cpp
    src/functions/function_table.cpp
    src/instructions/instruction_encoding.cpp
    src/operations/operation_registry.cpp
    src/operations/operation_validation.hpp
    src/storage/capture_plan_pool.cpp
    src/storage/code_store.cpp
    src/storage/instruction_map.cpp
    src/storage/literal_pool.cpp
    include/code/functions/arity.hpp
    include/code/functions/function_body.hpp
    include/code/functions/function_builder.hpp
    include/code/functions/function_signature.hpp
    include/code/functions/function_table.hpp
    include/code/functions/function_update.hpp
    include/code/functions/native_function.hpp
    include/code/functions/native_scratch.hpp
    include/code/identifiers.hpp
    include/code/instructions/instruction_encoding.hpp
    include/code/instructions/instruction_traversal.hpp
    include/code/operations/core/arithmetic.hpp
    include/code/operations/core/catalog.hpp
    include/code/operations/core/closures.hpp
    include/code/operations/core/control_flow.hpp
    include/code/operations/core/patterns.hpp
    include/code/operations/core/values.hpp
    include/code/operations/core/variables.hpp
    include/code/operations/core_operations.hpp
    include/code/operations/impl/operation_catalog.hpp
    include/code/operations/operands.hpp
    include/code/operations/operation.hpp
    include/code/operations/operation_registry.hpp
    include/code/program_context.hpp
    include/code/storage/capture_plan_pool.hpp
    include/code/storage/code_store.hpp
    include/code/storage/instruction_map.hpp
    include/code/storage/literal_pool.hpp
    include/code/values/native_global.hpp
    include/code/values/runtime_abi.hpp
    include/code/values/scoped_root.hpp
    include/code/values/value.hpp
)
target_include_directories(lama-code PUBLIC include PRIVATE src)
target_include_directories(lama-code SYSTEM PUBLIC "${LAMA_RUNTIME_SOURCE_DIR}")
target_link_libraries(lama-code PUBLIC lama-binary-io lama-diagnostics)
target_compile_features(lama-code PUBLIC cxx_std_20)
