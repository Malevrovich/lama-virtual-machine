add_library(lama-bytecode-runner STATIC
    src/load_modules.cpp
    src/load_modules.hpp
    src/run_bytecode.cpp
    include/bytecode_runner/run_bytecode.hpp
)
target_include_directories(lama-bytecode-runner PUBLIC include)
target_link_libraries(lama-bytecode-runner
    PRIVATE lama-bytecode-loader lama-bytecode-translator lama-code lama-diagnostics
            lama-execution lama-runtime-api lama-stdlib lama-verification
)
target_compile_features(lama-bytecode-runner PUBLIC cxx_std_20)
