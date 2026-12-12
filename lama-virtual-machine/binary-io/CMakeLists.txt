add_library(lama-binary-io INTERFACE)
target_include_directories(lama-binary-io INTERFACE include)
target_link_libraries(lama-binary-io INTERFACE lama-diagnostics)
target_compile_features(lama-binary-io INTERFACE cxx_std_20)
