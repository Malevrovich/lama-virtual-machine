add_library(lama-code STATIC
    src/code_store.cpp
    src/function_body.cpp
    src/function_builder.cpp
    src/function_diagnostics.hpp
    src/function_table.cpp
    src/function_traversal.cpp
    src/source_map.cpp
    src/operations/operation_registry.cpp
    src/operations/operation_validation.hpp
    src/verification/function_verifier.cpp
    include/code/code/code_store.hpp
    include/code/code/function_body.hpp
    include/code/code/function_builder.hpp
    include/code/code/function_table.hpp
    include/code/code/function_traversal.hpp
    include/code/code/impl/instruction_encoding.hpp
    include/code/code/native_function.hpp
    include/code/code/source_map.hpp
    include/code/identifiers.hpp
    include/code/operations/core/arithmetic.hpp
    include/code/operations/core/catalog.hpp
    include/code/operations/core/control_flow.hpp
    include/code/operations/core/values.hpp
    include/code/operations/core_operations.hpp
    include/code/operations/impl/operation_catalog.hpp
    include/code/operations/operation.hpp
    include/code/operations/operation_registry.hpp
    include/code/values/value.hpp
    include/code/verification/function_verifier.hpp
)
target_include_directories(lama-code PUBLIC include PRIVATE src)
target_link_libraries(lama-code PUBLIC lama-binary-io lama-diagnostics)
target_compile_features(lama-code PUBLIC cxx_std_20)
