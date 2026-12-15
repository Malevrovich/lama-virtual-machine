#pragma once

#include <filesystem>
#include <span>
#include <vector>

#include "bytecode_translator/translate_modules.hpp"

namespace lama::bytecode_runner {

struct LoadedModules {
  std::vector<bytecode_translator::ModuleTranslationInput> inputs;
  /// @brief Retained for diagnostics after translation releases the file sections.
  std::vector<std::filesystem::path> paths;
};

/// @brief Loads each file dependency once, before its importers, with the main module last.
LoadedModules LoadModules(const std::filesystem::path& main_path, std::span<const std::filesystem::path> include_paths);

}  // namespace lama::bytecode_runner
