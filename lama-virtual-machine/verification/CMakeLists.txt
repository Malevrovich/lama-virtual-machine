add_library(lama-verification STATIC
    src/function_batch_verifier.hpp
    src/function_publication.cpp
    src/function_targets.cpp
    src/function_verifier.cpp
    src/verifiers/call_verifier.cpp
    src/verifiers/call_verifier.hpp
    src/verifiers/closure_verifier.cpp
    src/verifiers/closure_verifier.hpp
    src/verifiers/eof_verifier.cpp
    src/verifiers/eof_verifier.hpp
    src/verifiers/jump_verifier.cpp
    src/verifiers/jump_verifier.hpp
    src/verifiers/literal_verifier.cpp
    src/verifiers/literal_verifier.hpp
    src/verifiers/slot_bounds.cpp
    src/verifiers/slot_bounds.hpp
    src/verifiers/slot_verifier.cpp
    src/verifiers/slot_verifier.hpp
    src/verifiers/structure_verifier.cpp
    src/verifiers/structure_verifier.hpp
    src/verifiers/visit_operands.hpp
    include/verification/function_publication.hpp
    include/verification/function_verifier.hpp
)
target_include_directories(lama-verification PUBLIC include PRIVATE src)
target_link_libraries(lama-verification PUBLIC lama-code PRIVATE lama-diagnostics)
