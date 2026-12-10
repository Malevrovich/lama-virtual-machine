cmake_minimum_required(VERSION 3.26)
project(lama-virtual-machine LANGUAGES C CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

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
add_library(lama-runtime STATIC IMPORTED)
set_target_properties(lama-runtime PROPERTIES IMPORTED_LOCATION "${runtime_archive}")
add_dependencies(lama-runtime lama-runtime-archive)

include(CTest)
if(BUILD_TESTING)
    include(../cmake/LamaTests.cmake)
endif()

add_subdirectory(binary-io)
add_subdirectory(diagnostics)
add_subdirectory(bytecode-format)
add_subdirectory(distribution-bytecode)
add_subdirectory(bytecode-loader)
add_subdirectory(code)
add_subdirectory(verification)
add_subdirectory(execution)
add_subdirectory(stdlib)
add_subdirectory(bytecode-translator)
add_subdirectory(bytecode-runner)
add_subdirectory(cli)
if(BUILD_TESTING)
    add_subdirectory(binary-io/tests)
    add_subdirectory(distribution-bytecode/tests)
    add_subdirectory(bytecode-loader/tests)
    add_subdirectory(execution/tests)
    add_subdirectory(bytecode-translator/tests)
    add_subdirectory(tests)
endif()
