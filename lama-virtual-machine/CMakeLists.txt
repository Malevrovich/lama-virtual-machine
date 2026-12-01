cmake_minimum_required(VERSION 3.26)
project(lama-virtual-machine LANGUAGES C CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    include(GoogleTest)
    set(BUILD_GMOCK OFF)
    set(INSTALL_GTEST OFF)
    FetchContent_Declare(googletest
        URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.18.0
        URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
    )
    FetchContent_MakeAvailable(googletest)

    get_filename_component(LAMA_CORPUS_DIR "${PROJECT_SOURCE_DIR}/../corpus" ABSOLUTE)
    set(LAMA_TEST_BYTECODE_DIR "${PROJECT_BINARY_DIR}/test-data/bytecode")
    add_test(NAME prepare-lama-bytecode
        COMMAND bash "${PROJECT_SOURCE_DIR}/tests/prepare-bytecode.sh"
            "${LAMA_CORPUS_DIR}" "${LAMA_TEST_BYTECODE_DIR}"
    )
    set_tests_properties(prepare-lama-bytecode PROPERTIES FIXTURES_SETUP lama_bytecode)
endif()

add_subdirectory(binary-io)
add_subdirectory(distribution-bytecode)
add_subdirectory(bytecode-loader)
add_subdirectory(execution)
if(BUILD_TESTING)
    add_subdirectory(binary-io/tests)
    add_subdirectory(distribution-bytecode/tests)
    add_subdirectory(bytecode-loader/tests)
    add_subdirectory(execution/tests)
    add_subdirectory(../bytecode-dumper bytecode-dumper)
    add_subdirectory(../bytecode-dumper/tests bytecode-dumper/tests)
endif()

add_executable(lama-virtual-machine main.cpp)
target_link_libraries(lama-virtual-machine PRIVATE lama-bytecode-loader)
