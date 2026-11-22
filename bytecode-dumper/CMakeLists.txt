cmake_minimum_required(VERSION 3.16)
project(bytecode-dumper LANGUAGES CXX)

if(NOT TARGET lama-bytecode)
    add_subdirectory(../lama-virtual-machine/bytecode lama-bytecode)
endif()

add_executable(bytecode-dumper main.cpp)
target_link_libraries(bytecode-dumper PRIVATE lama-bytecode)
set_target_properties(bytecode-dumper PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
