add_library(lama-bytecode-loader-test-support STATIC
    binary_writer.cpp
    bytecode_file_writer.cpp
)
target_include_directories(lama-bytecode-loader-test-support PUBLIC . ../../src)
target_link_libraries(lama-bytecode-loader-test-support PUBLIC lama-bytecode-loader lama-binary-io)
