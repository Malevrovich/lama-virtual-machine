#pragma once

#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "bytecode_loader/bytecode_module.hpp"

namespace lama::bytecode_runner {

struct LoadedModule {
  std::string name;
  std::optional<BytecodeModule> bytecode;  ///< Cleared when the translator takes ownership.
  std::filesystem::path path;
};

/// @brief Loads each file dependency once, before its importers, with the main module last.
std::vector<LoadedModule> LoadModules(const std::filesystem::path& main_path,
                                      std::span<const std::filesystem::path> include_paths);

}  // namespace lama::bytecode_runner
