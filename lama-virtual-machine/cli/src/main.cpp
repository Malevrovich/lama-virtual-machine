#include <cerrno>
#include <filesystem>
#include <iostream>
#include <span>
#include <string_view>
#include <unistd.h>
#include <vector>

#include "bytecode_runner/run_bytecode.hpp"
#include "diagnostics/cli.hpp"

namespace {

int Usage() {
  std::cerr << "usage: lama-virtual-machine [--debug] [-I DIR]... [--] <module.bc> [args...]\n";
  return 1;
}

}  // namespace

int main(int argc, char** argv) {
  bool debug = false;
  int first = 1;
  try {
    std::vector<std::filesystem::path> include_paths;
    while (first < argc) {
      const std::string_view option(argv[first]);
      if (option == "--debug") {
        debug = true;
      } else if (option == "-I") {
        if (++first == argc) return Usage();
        include_paths.emplace_back(argv[first]);
      } else if (option == "--") {
        ++first;
        break;
      } else {
        break;
      }
      ++first;
    }

    if (first >= argc) return Usage();
    if (!debug && ::access(argv[first], F_OK) != 0 && errno == ENOENT) {
      std::cerr << "Failed to load unit '" << std::filesystem::path(argv[first]).stem().string() << "'\n";
      return 1;
    }

    lama::bytecode_runner::RunBytecode({argv + first, argv + argc}, include_paths);
    return 0;
  } catch (...) {
    return lama::diagnostics::ReportFailure(argv[first], debug);
  }
}
