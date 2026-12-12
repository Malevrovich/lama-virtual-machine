#include "load_modules.hpp"

#include <cstddef>
#include <format>
#include <unordered_map>
#include <utility>

#include "diagnostics/program_error.hpp"

namespace lama::bytecode_runner {
namespace {

struct PendingModule {
  LoadedModule module;
  std::size_t next_import{};
};

enum class LoadState { kPending, kLoaded };

BytecodeModule LoadModule(const std::filesystem::path& path, diagnostics::LegacyLocation location) {
  try {
    return LoadBytecodeModule(path);
  } catch (const diagnostics::ProgramError& error) {
    throw diagnostics::ProgramError(error.Reason(), std::move(location));
  }
}

}  // namespace

std::vector<LoadedModule> LoadModules(const std::filesystem::path& main_path) {
  const auto directory = main_path.parent_path();
  const auto main_name = main_path.stem().string();
  std::vector<LoadedModule> modules;
  std::vector<PendingModule> pending;
  pending.push_back({{main_name, LoadModule(main_path, main_path), main_path}});
  std::unordered_map<std::string, LoadState> states{{main_name, LoadState::kPending}};

  // Finish each module after visiting its imports in file order.
  while (!pending.empty()) {
    auto& [importer, next_import] = pending.back();
    if (next_import == importer.bytecode.imports.size()) {
      states.at(importer.name) = LoadState::kLoaded;
      modules.push_back(std::move(importer));
      pending.pop_back();
      continue;
    }

    const auto& name = importer.bytecode.imports[next_import++];
    if (name == "Std") continue;
    const auto [state, inserted] = states.try_emplace(name, LoadState::kPending);
    if (!inserted) {
      if (state->second == LoadState::kPending) {
        throw diagnostics::ProgramError(std::format("circular import '{}'", name),
                                        diagnostics::ModuleLocation{.module = importer.name});
      }
      continue;
    }

    const std::filesystem::path import_name(name);
    if (name.empty() || name == "." || name == ".." || import_name != import_name.filename()) {
      throw diagnostics::ProgramError(std::format("invalid import name '{}'", name),
                                      diagnostics::ModuleLocation{.module = importer.name});
    }
    const auto path = directory / (name + ".bc");
    pending.push_back({{name, LoadModule(path, diagnostics::ImportLocation{importer.name, name, path}), path}});
  }
  return modules;
}

}  // namespace lama::bytecode_runner
