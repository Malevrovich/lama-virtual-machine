#include "diagnostics/program_error.hpp"

#include <format>
#include <utility>

namespace lama::diagnostics {

ProgramError::ProgramError(std::string reason, LegacyLocation location)
    : std::runtime_error(FormatError(reason, location)), reason_(std::move(reason)), location_(std::move(location)) {}

std::string DescribeModule(std::string_view module, std::optional<std::uint32_t> line) {
  if (line) return std::format("module '{}:{}'", module, *line);
  return std::format("module '{}'", module);
}

std::string FormatError(std::string_view reason, const LegacyLocation& location) {
  if (const auto* path = std::get_if<std::filesystem::path>(&location)) {
    return std::format("{}: {}", path->string(), reason);
  }
  if (const auto* code = std::get_if<CodeLocation>(&location)) {
    return std::format("code at 0x{:08x}: {}", code->byte_offset, reason);
  }
  if (const auto* module = std::get_if<ModuleLocation>(&location)) {
    const auto name = DescribeModule(module->module, module->line);
    if (module->byte_offset) return std::format("{}: code at 0x{:08x}: {}", name, *module->byte_offset, reason);
    return std::format("{}: {}", name, reason);
  }
  if (const auto* import = std::get_if<ImportLocation>(&location)) {
    return std::format("module '{}': cannot load import '{}' from '{}': {}", import->importer, import->imported,
                       import->path.string(), reason);
  }
  return std::string(reason);
}

}  // namespace lama::diagnostics
