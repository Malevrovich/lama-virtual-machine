#include "load_modules.hpp"

#include <cstddef>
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

diagnostics::Location ImportSite(const PendingModule& importer) {
  const auto& import = importer.module.bytecode->imports[importer.next_import - 1];
  return {.file = diagnostics::FileLocation{importer.module.path, import.record},
          .source = diagnostics::SourcePosition{importer.module.name}};
}

}  // namespace

std::vector<LoadedModule> LoadModules(const std::filesystem::path& main_path) {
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
      const auto path = directory / (name + ".bc");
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
