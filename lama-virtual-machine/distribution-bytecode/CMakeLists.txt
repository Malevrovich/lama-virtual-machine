if(NOT TARGET lama-binary-io)
    add_subdirectory(../binary-io lama-binary-io)
endif()
if(NOT TARGET lama-bytecode-format)
    add_subdirectory(../bytecode-format lama-bytecode-format)
endif()
if(NOT TARGET lama-diagnostics)
    add_subdirectory(../diagnostics lama-diagnostics)
endif()

include(FetchContent)
FetchContent_Declare(boost_pfr
    URL https://codeload.github.com/boostorg/pfr/tar.gz/refs/tags/boost-1.87.0
    URL_HASH SHA256=0fef7062020959216582e80a23b5bbc091b6f1a5f8762f12fa5ce9458d6f1617
    SOURCE_SUBDIR include
)
FetchContent_MakeAvailable(boost_pfr)
add_library(lama-boost-pfr INTERFACE)
target_include_directories(lama-boost-pfr SYSTEM INTERFACE "${boost_pfr_SOURCE_DIR}/include")

add_library(lama-distribution-bytecode STATIC
    src/instruction_decoder.cpp
    src/operand_reader.cpp
    include/distribution_bytecode/impl/operand_reader.hpp
    include/distribution_bytecode/instruction.hpp
    include/distribution_bytecode/instruction_decoder.hpp
    include/distribution_bytecode/instructions/arithmetic.hpp
    include/distribution_bytecode/instructions/control_flow.hpp
    include/distribution_bytecode/instructions/patterns.hpp
    include/distribution_bytecode/instructions/values.hpp
    include/distribution_bytecode/instructions/variables.hpp
)
target_include_directories(lama-distribution-bytecode PUBLIC include)
target_link_libraries(lama-distribution-bytecode
    PUBLIC lama-bytecode-format lama-boost-pfr lama-diagnostics
    PRIVATE lama-binary-io
)
target_compile_features(lama-distribution-bytecode PUBLIC cxx_std_20)
