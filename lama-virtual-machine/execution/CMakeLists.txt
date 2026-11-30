add_library(lama-execution STATIC
    src/operations/operation_registry.cpp
    include/execution/identifiers.hpp
    include/execution/operations/operation.hpp
    include/execution/operations/operation_registry.hpp
)
target_include_directories(lama-execution PUBLIC include)
target_compile_features(lama-execution PUBLIC cxx_std_20)
