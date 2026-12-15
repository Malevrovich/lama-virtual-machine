#include "load_modules.hpp"

#include <cstddef>
#include <string>
#include <system_error>
#include <unordered_map>
#include <utility>

#include "bytecode_loader/bytecode_module.hpp"
#include "diagnostics/error.hpp"

namespace lama::bytecode_runner {
namespace {

struct PendingModule {
  bytecode_translator::ModuleTranslationInput input;
  std::filesystem::path path;
  std::size_t next_import{};
};

enum class LoadState { kPending, kLoaded };

PendingModule LoadModule(const std::filesystem::path& path) {
  return {{path.stem().string(), LoadBytecodeModule(path)}, path};
}

std::filesystem::path FindImport(const std::filesystem::path& directory, const std::string& name,
                                 std::span<const std::filesystem::path> include_paths) {
  const auto filename = name + ".bc";
  const auto local = directory / filename;
  const auto present = [](const std::filesystem::path& path) {
    // Let the loader report an inaccessible file instead of silently trying another module.
    std::error_code error;
    return std::filesystem::exists(path, error) || error;
  };
  if (include_paths.empty() || present(local)) return local;
  for (const auto& include : include_paths) {
    auto candidate = include / filename;
    if (present(candidate)) return candidate;
  }
  return local;
}

diagnostics::Location ImportSite(const PendingModule& importer) {
  const auto& import = importer.input.module.imports[importer.next_import - 1];
  return {.file = diagnostics::FileLocation{importer.path, import.record},
          .source = diagnostics::SourcePosition{importer.input.name}};
}

}  // namespace

LoadedModules LoadModules(const std::filesystem::path& main_path,
                          std::span<const std::filesystem::path> include_paths) {
  const auto directory = main_path.parent_path();
  LoadedModules modules;
  std::vector<PendingModule> pending;
  pending.push_back(LoadModule(main_path));
  std::unordered_map<std::string, LoadState> states{{pending.back().input.name, LoadState::kPending}};

  // Finish each module after visiting its imports in file order.
  try {
    while (!pending.empty()) {
      auto& [importer, source_path, next_import] = pending.back();
      if (next_import == importer.module.imports.size()) {
        states.at(importer.name) = LoadState::kLoaded;
        modules.inputs.push_back(std::move(importer));
        modules.paths.push_back(std::move(source_path));
        pending.pop_back();
        continue;
      }

      const auto& name = importer.module.imports[next_import++].name;
      if (name == "Std") continue;
      const auto [state, inserted] = states.try_emplace(name, LoadState::kPending);
      if (!inserted) {
        if (state->second == LoadState::kPending) {
          throw diagnostics::Error("circular import '{}'", name);
        }
        continue;
      }

      const std::filesystem::path import_name(name);
      if (name.empty() || name == "." || name == ".." || import_name != import_name.filename()) {
        throw diagnostics::Error("invalid import name '{}'", name);
      }
      const auto path = FindImport(directory, name, include_paths);
      pending.push_back(LoadModule(path));
    }
  } catch (diagnostics::Error& error) {
    auto stage = error.Frames().empty() ? diagnostics::Stage::kLinking : diagnostics::Stage::kImport;
    for (auto it = pending.rbegin(); it != pending.rend(); ++it) {
      error.AddFrame(stage, ImportSite(*it));
      stage = diagnostics::Stage::kImport;
    }
    throw;
  }
  return modules;
}

}  // namespace lama::bytecode_runner
