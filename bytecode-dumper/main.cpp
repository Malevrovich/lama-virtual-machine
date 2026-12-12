#include <format>
#include <iostream>
#include <string_view>

#include "diagnostics/cli.hpp"
#include "dumper/module.hpp"

int main(int argc, char* argv[]) {
  if (argc == 2 && (std::string_view(argv[1]) == "--help" || std::string_view(argv[1]) == "-h")) {
    std::cout << std::format("Usage: {} [--debug] <file.bc>\n", argv[0]);
    return 0;
  }

  const bool debug = argc > 1 && std::string_view(argv[1]) == "--debug";
  if (argc != (debug ? 3 : 2)) {
    std::cerr << std::format("Usage: {} [--debug] <file.bc>\n", argv[0]);
    return 1;
  }

  const auto* path = argv[argc - 1];
  try {
    lama::dumper::LoadModule(path).Dump(std::cout);
    if (!std::cout.flush()) {
      std::cerr << "Failed to write bytecode dump\n";
      return 1;
    }
  } catch (...) {
    return lama::diagnostics::ReportFailure(path, debug);
  }
  return 0;
}
