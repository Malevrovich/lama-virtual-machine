add_library(lama-distribution-bytecode STATIC
    src/instruction_decoder.cpp
    include/distribution_bytecode/instruction.hpp
    include/distribution_bytecode/instruction_decoder.hpp
    include/distribution_bytecode/instructions/control_flow.hpp
    include/distribution_bytecode/instructions/operands.hpp
    include/distribution_bytecode/instructions/patterns.hpp
    include/distribution_bytecode/instructions/values.hpp
    include/distribution_bytecode/opcode.hpp
)
target_include_directories(lama-distribution-bytecode PUBLIC include)
target_compile_features(lama-distribution-bytecode PUBLIC cxx_std_20)
