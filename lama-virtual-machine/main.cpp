#include <array>
#include <exception>
#include <iostream>

#include "cli/run_bytecode.hpp"
#include "execution/values/value.hpp"

namespace {

struct ModuleFinished {
  lama::execution::Value result;
};

}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: lama-virtual-machine <module.bc>\n";
    return 1;
  }

  try {
    const std::array arguments{lama::execution::BoxInteger(0), lama::execution::BoxInteger(0)};
    lama::cli::RunBytecode(argv[1], arguments,
                           [](const lama::execution::Value& result) { throw ModuleFinished{result}; });
  } catch (const ModuleFinished& finished) {
    return finished.result == lama::execution::BoxInteger(0) ? 0 : 1;
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
