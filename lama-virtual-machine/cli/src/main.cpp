#include <iostream>
#include <string_view>

#include "bytecode_runner/run_bytecode.hpp"
#include "diagnostics/cli.hpp"

int main(int argc, char** argv) {
  const bool debug = argc > 1 && std::string_view(argv[1]) == "--debug";
  if (argc != (debug ? 3 : 2)) {
    std::cerr << "usage: lama-virtual-machine [--debug] <module.bc>\n";
    return 1;
  }

  const auto* path = argv[argc - 1];
  try {
    lama::bytecode_runner::RunBytecode(path);
    return 0;
  } catch (...) {
    return lama::diagnostics::ReportFailure(path, debug);
  }
}
