#include <array>
#include <exception>
#include <iostream>

#include "bytecode_runner/run_bytecode.hpp"
#include "code/values/value.hpp"
#include "report_error.hpp"

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: lama-virtual-machine <module.bc>\n";
    return 1;
  }

  try {
    constexpr std::array arguments{lama::execution::BoxInteger(0), lama::execution::BoxInteger(0)};
    lama::bytecode_runner::RunBytecode(argv[1], arguments);
    return 0;
  } catch (const std::exception& error) {
    std::cerr << lama::cli::FormatCliError(&error, argv[1]) << '\n';
    return 1;
  } catch (...) {
    std::cerr << lama::cli::FormatCliError(nullptr, argv[1]) << '\n';
    return 1;
  }
}
