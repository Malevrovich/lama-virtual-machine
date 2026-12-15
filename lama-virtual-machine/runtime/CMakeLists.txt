set(LAMA_RUNTIME_SOURCE_DIR "${PROJECT_SOURCE_DIR}/../Lama/runtime" CACHE PATH "Directory containing Lama runtime headers")
set(LAMA_RUNTIME_ARCHIVE "" CACHE FILEPATH "Path to the Lama runtime archive")
set(runtime_archive "${LAMA_RUNTIME_ARCHIVE}")
if(runtime_archive STREQUAL "")
    find_program(LAMA_RUNTIME_MAKE NAMES gmake make REQUIRED)
    set(runtime_build_dir "${PROJECT_BINARY_DIR}/lama-runtime")
    set(runtime_archive "${runtime_build_dir}/runtime.a")
    file(GLOB runtime_sources CONFIGURE_DEPENDS
        "${LAMA_RUNTIME_SOURCE_DIR}/*.c"
        "${LAMA_RUNTIME_SOURCE_DIR}/*.h"
        "${LAMA_RUNTIME_SOURCE_DIR}/*.S"
    )
    add_custom_command(
        OUTPUT "${runtime_archive}"
        # Lama's Makefile misses some header dependencies, so -B forces the objects to rebuild.
        COMMAND "${LAMA_RUNTIME_MAKE}" -B
            "CC=${CMAKE_C_COMPILER}" LAMA_ENV=0 "BUILD_DIR=${runtime_build_dir}"
        DEPENDS "${LAMA_RUNTIME_SOURCE_DIR}/Makefile" ${runtime_sources}
        WORKING_DIRECTORY "${LAMA_RUNTIME_SOURCE_DIR}"
        VERBATIM
    )
endif()
add_custom_target(lama-runtime-archive DEPENDS "${runtime_archive}")
add_library(lama-runtime STATIC IMPORTED GLOBAL)
set_target_properties(lama-runtime PROPERTIES IMPORTED_LOCATION "${runtime_archive}")
add_dependencies(lama-runtime lama-runtime-archive)

# The C++ interface also works with the moving-GC fixture in place of the C archive.
add_library(lama-runtime-api STATIC
    include/runtime/native_arguments.hpp
    include/runtime/native_global.hpp
    include/runtime/native_scratch.hpp
    include/runtime/runtime_abi.hpp
    include/runtime/runtime_context.hpp
    include/runtime/scoped_root.hpp
    include/runtime/value.hpp
    src/native_scratch.cpp
    src/runtime_context.cpp
)
target_include_directories(lama-runtime-api PUBLIC include)
target_include_directories(lama-runtime-api SYSTEM PUBLIC "${LAMA_RUNTIME_SOURCE_DIR}")
target_link_libraries(lama-runtime-api PUBLIC lama-diagnostics)
target_compile_features(lama-runtime-api PUBLIC cxx_std_20)
