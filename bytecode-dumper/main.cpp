#include <exception>
#include <format>
#include <iostream>
#include <string_view>

#include "bytecode/bytecode_module.hpp"

int main(int argc, char* argv[]) {
  if (argc == 2 && (std::string_view(argv[1]) == "--help" || std::string_view(argv[1]) == "-h")) {
    std::cout << std::format("Usage: {} <file.bc>\n", argv[0]);
    return 0;
  }

  if (argc != 2) {
    std::cerr << std::format("Usage: {} <file.bc>\n", argv[0]);
    return 1;
  }

  const auto* path = argv[1];
  try {
    lama::LoadBytecodeModule(path).Dump(std::cout);
    if (!std::cout.flush()) {
      std::cerr << "Failed to write bytecode dump\n";
      return 1;
    }
  } catch (const std::exception& error) {
    std::cerr << path << ": " << error.what() << '\n';
    return 1;
  }
  return 0;
}
