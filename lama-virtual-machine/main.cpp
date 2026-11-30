#include <exception>
#include <iostream>

#include "bytecode_loader/bytecode_module.hpp"

int main(int argc, char* argv[]) {
  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <file.bc>\n";
    return 1;
  }

  try {
    const auto module = lama::LoadBytecodeModule(argv[1]);
    std::cout << "Loaded " << module.code.size() << " bytes of bytecode.\n";
  } catch (const std::exception& error) {
    std::cerr << argv[1] << ": " << error.what() << '\n';
    return 1;
  }
  return 0;
}
