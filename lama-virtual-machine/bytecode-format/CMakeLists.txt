add_library(lama-bytecode-format INTERFACE
    include/bytecode_format/opcode.hpp
    include/bytecode_format/operands.hpp
)
target_include_directories(lama-bytecode-format INTERFACE include)
target_compile_features(lama-bytecode-format INTERFACE cxx_std_20)
