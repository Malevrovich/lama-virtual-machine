add_library(lama-stdlib STATIC
    include/stdlib/std_functions.hpp
    src/std_functions.cpp
)
target_include_directories(lama-stdlib PUBLIC include)
target_include_directories(lama-stdlib SYSTEM PRIVATE "${LAMA_RUNTIME_SOURCE_DIR}")
target_link_libraries(lama-stdlib PUBLIC lama-code PRIVATE lama-runtime)
