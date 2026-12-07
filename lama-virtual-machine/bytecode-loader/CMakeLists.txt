if(NOT TARGET lama-binary-io)
    add_subdirectory(../binary-io lama-binary-io)
endif()
if(NOT TARGET lama-bytecode-format)
    add_subdirectory(../bytecode-format lama-bytecode-format)
endif()
if(NOT TARGET lama-diagnostics)
    add_subdirectory(../diagnostics lama-diagnostics)
endif()

add_library(lama-bytecode-loader STATIC
    src/binary_io.cpp
    src/binary_io.hpp
    src/bytecode_file.cpp
    src/bytecode_file.hpp
    src/bytecode_module.cpp
    src/string_table.cpp
    include/bytecode_loader/bytecode_module.hpp
    include/bytecode_loader/string_table.hpp
)
target_include_directories(lama-bytecode-loader PUBLIC include)
target_link_libraries(lama-bytecode-loader PUBLIC lama-bytecode-format lama-diagnostics PRIVATE lama-binary-io)
target_compile_features(lama-bytecode-loader PUBLIC cxx_std_20)
