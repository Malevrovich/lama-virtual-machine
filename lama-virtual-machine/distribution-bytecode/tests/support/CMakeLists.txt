add_library(lama-distribution-bytecode-test-support INTERFACE)
target_include_directories(lama-distribution-bytecode-test-support INTERFACE .)
target_link_libraries(lama-distribution-bytecode-test-support INTERFACE lama-distribution-bytecode lama-binary-io)
