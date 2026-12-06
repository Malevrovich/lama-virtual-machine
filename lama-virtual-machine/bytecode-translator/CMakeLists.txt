add_library(lama-bytecode-translator STATIC
    src/prepare_modules.cpp
    include/bytecode_translator/prepare_modules.hpp
)
target_include_directories(lama-bytecode-translator PUBLIC include)
target_link_libraries(lama-bytecode-translator PUBLIC lama-bytecode-loader lama-execution)
target_compile_features(lama-bytecode-translator PUBLIC cxx_std_20)
