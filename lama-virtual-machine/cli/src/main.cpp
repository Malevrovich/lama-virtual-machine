#include <iostream>
#include <span>
#include <string_view>

#include "bytecode_runner/run_bytecode.hpp"
#include "diagnostics/cli.hpp"

int main(int argc, char** argv) {
  const bool debug = argc > 1 && std::string_view(argv[1]) == "--debug";
  const int first = debug ? 2 : 1;
  if (argc <= first) {
    std::cerr << "usage: lama-virtual-machine [--debug] <module.bc> [args...]\n";
    return 1;
  }

  try {
    lama::bytecode_runner::RunBytecode({argv + first, argv + argc});
    return 0;
  } catch (...) {
    return lama::diagnostics::ReportFailure(argv[first], debug);
  }
}
