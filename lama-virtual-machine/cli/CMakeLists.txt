add_executable(lama-virtual-machine
    src/main.cpp
    src/report_error.hpp
    src/run_bytecode.cpp
    src/run_bytecode.hpp
)
target_link_libraries(lama-virtual-machine PRIVATE lama-bytecode-translator lama-execution lama-stdlib lama-runtime)

# The Make targets find the executable at the top level of the VM build directory.
set_target_properties(lama-virtual-machine PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
