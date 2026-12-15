add_library(lama-execution STATIC
    src/operations/core/arithmetic.cpp
    src/operations/core/closures.cpp
    src/operations/core/control_flow.cpp
    src/operations/core/patterns.cpp
    src/operations/core/strings.cpp
    src/operations/core/values.cpp
    src/operations/core/variables.cpp
    src/operations/core_operations.cpp
    src/vm/vm.cpp
    src/vm/activation_stack.cpp
    src/values/operand_stack.cpp
    src/values/global_variables.cpp
    src/values/value_storage.cpp
    src/runtime/runtime_context.cpp
    include/execution/runtime/runtime_context.hpp
    include/execution/values/value_storage.hpp
    include/execution/values/operand_stack.hpp
    include/execution/values/global_variables.hpp
    include/execution/vm/vm.hpp
    include/execution/vm/activation_stack.hpp
)
target_include_directories(lama-execution PUBLIC include)
target_include_directories(lama-execution PRIVATE src)
target_include_directories(lama-execution SYSTEM PRIVATE "${LAMA_RUNTIME_SOURCE_DIR}")
target_link_libraries(lama-execution PUBLIC lama-code)
target_compile_features(lama-execution PUBLIC cxx_std_20)
