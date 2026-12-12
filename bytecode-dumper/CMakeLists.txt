cmake_minimum_required(VERSION 3.26)
project(bytecode-dumper LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT TARGET lama-distribution-bytecode)
    add_subdirectory(../lama-virtual-machine/distribution-bytecode lama-distribution-bytecode)
endif()
if(NOT TARGET lama-bytecode-loader)
    add_subdirectory(../lama-virtual-machine/bytecode-loader lama-bytecode-loader)
endif()

add_library(lama-bytecode-dumper STATIC
    src/instruction.cpp
    src/instruction_sequence.cpp
    src/module.cpp
    src/site.hpp
    src/module_dump.cpp
    src/module_validation.cpp
    include/dumper/instruction.hpp
    include/dumper/instruction_sequence.hpp
    include/dumper/module.hpp
    include/dumper/operations.hpp
    include/dumper/operands.hpp
)
target_include_directories(lama-bytecode-dumper PUBLIC include)
target_link_libraries(lama-bytecode-dumper
    PUBLIC lama-bytecode-loader lama-distribution-bytecode
    PRIVATE lama-boost-pfr
)

add_executable(bytecode-dumper main.cpp)
target_link_libraries(bytecode-dumper PRIVATE lama-bytecode-dumper)

option(BUILD_TESTING "Build the tests" OFF)
include(CTest)
if(BUILD_TESTING)
    include(../cmake/LamaTests.cmake)
    add_subdirectory(../lama-virtual-machine/distribution-bytecode/tests/support distribution-bytecode-test-support)
    add_subdirectory(../lama-virtual-machine/bytecode-loader/tests/support bytecode-loader-test-support)
    add_subdirectory(tests)
endif()
