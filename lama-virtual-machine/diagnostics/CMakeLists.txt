add_library(lama-diagnostics STATIC
    src/cli.cpp
    include/diagnostics/cli.hpp
    src/error.cpp
    src/format.cpp
    include/diagnostics/error.hpp
    include/diagnostics/format.hpp
    src/program_error.cpp
    include/diagnostics/program_error.hpp
)
target_include_directories(lama-diagnostics PUBLIC include)
target_compile_features(lama-diagnostics PUBLIC cxx_std_20)
