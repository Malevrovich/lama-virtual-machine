add_library(lama-bytecode STATIC
    src/binary_io.cpp
    src/binary_io.hpp
    src/bytecode_file.cpp
    src/bytecode_file.hpp
    src/bytecode_module.cpp
    src/bytecode_module_validation.cpp
    src/bytecode_module_dump.cpp
    src/instruction.cpp
    src/instruction_decoder.cpp
    src/instruction_decoder.hpp
    src/instruction_sequence.cpp
    src/string_table.cpp
    include/bytecode/bytecode_module.hpp
    include/bytecode/instruction.hpp
    include/bytecode/instruction_sequence.hpp
    include/bytecode/instructions/control_flow.hpp
    include/bytecode/instructions/operands.hpp
    include/bytecode/instructions/patterns.hpp
    include/bytecode/instructions/values.hpp
    include/bytecode/string_table.hpp
)
target_include_directories(lama-bytecode PUBLIC include)
target_compile_features(lama-bytecode PUBLIC cxx_std_20)
set_target_properties(lama-bytecode PROPERTIES CXX_EXTENSIONS NO)
