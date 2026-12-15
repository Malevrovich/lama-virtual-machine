add_library(lama-bytecode-translator STATIC
    src/linking/module_linker.cpp
    src/linking/module_linker.hpp
    src/linking/symbol_table.hpp
    src/translate_modules.cpp
    src/translation/module_translator.cpp
    src/translation/module_translator.hpp
    src/translation/operations/function_operations.cpp
    src/translation/operations/variable_operations.cpp
    include/bytecode_translator/translate_modules.hpp
)
target_include_directories(lama-bytecode-translator PUBLIC include PRIVATE src)
target_link_libraries(lama-bytecode-translator
    PUBLIC lama-bytecode-loader lama-code
    PRIVATE lama-distribution-bytecode lama-stdlib lama-runtime-api lama-runtime
)
target_compile_features(lama-bytecode-translator PUBLIC cxx_std_20)
