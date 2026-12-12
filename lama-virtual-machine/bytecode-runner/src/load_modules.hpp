#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "bytecode_loader/bytecode_module.hpp"

namespace lama::bytecode_runner {

struct LoadedModule {
  std::string name;
  BytecodeModule bytecode;
  std::filesystem::path path;
};

/// @brief Loads each file dependency once, before its importers, with the main module last.
std::vector<LoadedModule> LoadModules(const std::filesystem::path& main_path);

}  // namespace lama::bytecode_runner
