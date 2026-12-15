#include "load_modules.hpp"

#include <cstddef>
#include <system_error>
#include <unordered_map>
#include <utility>

#include "diagnostics/error.hpp"

namespace lama::bytecode_runner {
namespace {

struct PendingModule {
  LoadedModule module;
  std::size_t next_import{};
};

enum class LoadState { kPending, kLoaded };

LoadedModule LoadModule(const std::filesystem::path& path) {
  return {path.stem().string(), LoadBytecodeModule(path), path};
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
  const auto& import = importer.module.bytecode->imports[importer.next_import - 1];
  return {.file = diagnostics::FileLocation{importer.module.path, import.record},
          .source = diagnostics::SourcePosition{importer.module.name}};
}

}  // namespace

std::vector<LoadedModule> LoadModules(const std::filesystem::path& main_path,
                                      std::span<const std::filesystem::path> include_paths) {
  const auto directory = main_path.parent_path();
  const auto main_name = main_path.stem().string();
  std::vector<LoadedModule> modules;
  std::vector<PendingModule> pending;
  pending.push_back({LoadModule(main_path)});
  std::unordered_map<std::string, LoadState> states{{main_name, LoadState::kPending}};

  // Finish each module after visiting its imports in file order.
  try {
    while (!pending.empty()) {
      auto& [importer, next_import] = pending.back();
      if (next_import == importer.bytecode->imports.size()) {
        states.at(importer.name) = LoadState::kLoaded;
        modules.push_back(std::move(importer));
        pending.pop_back();
        continue;
      }

      const auto& name = importer.bytecode->imports[next_import++].name;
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
      pending.push_back({LoadModule(path)});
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
