cmake_minimum_required(VERSION 3.16)
project(lama-virtual-machine LANGUAGES C CXX)

add_executable(lama-virtual-machine main.cpp)
set_target_properties(lama-virtual-machine PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
