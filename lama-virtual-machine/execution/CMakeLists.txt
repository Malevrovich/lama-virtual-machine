add_library(lama-execution STATIC
    src/code/code_store.cpp
    src/code/function_body.cpp
    src/code/function_builder.cpp
    src/code/function_table.cpp
    src/code/instruction_encoding.hpp
    src/code/source_map.cpp
    src/operations/operation_registry.cpp
    src/operations/operation_validation.hpp
    src/operations/core_operations.cpp
    src/vm/vm.cpp
    src/verification/function_verifier.cpp
    include/execution/code/code_store.hpp
    include/execution/code/function_body.hpp
    include/execution/code/function_builder.hpp
    include/execution/code/function_table.hpp
    include/execution/code/source_map.hpp
    include/execution/identifiers.hpp
    include/execution/operations/operation.hpp
    include/execution/operations/impl/operation_catalog.hpp
    include/execution/operations/operation_registry.hpp
    include/execution/operations/core_operations.hpp
    include/execution/value.hpp
    include/execution/vm/vm.hpp
    include/execution/verification/function_verifier.hpp
)
target_include_directories(lama-execution PUBLIC include)
target_include_directories(lama-execution PRIVATE src)
target_link_libraries(lama-execution PRIVATE lama-binary-io)
target_compile_features(lama-execution PUBLIC cxx_std_20)
