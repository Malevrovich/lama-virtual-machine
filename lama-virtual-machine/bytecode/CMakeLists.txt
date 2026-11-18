add_library(lama-bytecode STATIC
    src/binary_io.cpp
    src/binary_io.hpp
    src/bytecode_parser.cpp
    include/bytecode/bytecode_file.hpp
    include/bytecode/bytecode_parser.hpp
)
target_include_directories(lama-bytecode PUBLIC include)
target_compile_features(lama-bytecode PUBLIC cxx_std_20)
set_target_properties(lama-bytecode PROPERTIES CXX_EXTENSIONS NO)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
