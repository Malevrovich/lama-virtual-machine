find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBFFI REQUIRED IMPORTED_TARGET libffi)

add_library(lama-stdlib STATIC
    include/stdlib/std_functions.hpp
    include/stdlib/std_globals.hpp
    src/adapters.cpp
    src/adapters.hpp
    src/formatted.cpp
    src/matching.cpp
    src/std_functions.cpp
    src/std_globals.cpp
)
target_include_directories(lama-stdlib PUBLIC include)
target_include_directories(lama-stdlib SYSTEM PRIVATE "${LAMA_RUNTIME_SOURCE_DIR}")
target_link_libraries(lama-stdlib PUBLIC lama-code PRIVATE lama-runtime PkgConfig::LIBFFI)
