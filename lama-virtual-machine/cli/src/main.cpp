#include <array>
#include <iostream>
#include <string_view>

#include "bytecode_runner/run_bytecode.hpp"
#include "code/values/value.hpp"
#include "diagnostics/cli.hpp"

int main(int argc, char** argv) {
  const bool debug = argc > 1 && std::string_view(argv[1]) == "--debug";
  if (argc != (debug ? 3 : 2)) {
    std::cerr << "usage: lama-virtual-machine [--debug] <module.bc>\n";
    return 1;
  }

  const auto* path = argv[argc - 1];
  try {
    constexpr std::array arguments{lama::execution::BoxInteger(0), lama::execution::BoxInteger(0)};
    lama::bytecode_runner::RunBytecode(path, arguments);
    return 0;
  } catch (...) {
    return lama::diagnostics::ReportFailure(path, debug);
  }
}
