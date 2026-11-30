cmake_minimum_required(VERSION 3.26)
project(bytecode-dumper LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT TARGET lama-bytecode)
    add_subdirectory(../lama-virtual-machine/bytecode lama-bytecode)
endif()

add_library(lama-bytecode-dumper STATIC
    src/instruction.cpp
    src/instruction_sequence.cpp
    src/module.cpp
    src/module_dump.cpp
    src/module_validation.cpp
    include/dumper/instruction.hpp
    include/dumper/instruction_sequence.hpp
    include/dumper/instructions/control_flow.hpp
    include/dumper/instructions/operands.hpp
    include/dumper/module.hpp
)
target_include_directories(lama-bytecode-dumper PUBLIC include)
target_link_libraries(lama-bytecode-dumper PUBLIC lama-bytecode)

add_executable(bytecode-dumper main.cpp)
target_link_libraries(bytecode-dumper PRIVATE lama-bytecode-dumper)
