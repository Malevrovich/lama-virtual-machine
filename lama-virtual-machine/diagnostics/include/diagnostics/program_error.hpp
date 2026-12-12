#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>

namespace lama::diagnostics {

struct CodeLocation {
  std::size_t byte_offset;
};

struct ModuleLocation {
  std::string module;
  std::optional<std::uint32_t> line;
  std::optional<std::size_t> byte_offset;
};

struct ImportLocation {
  std::string importer;
  std::string imported;
  std::filesystem::path path;
};

using LegacyLocation =
    std::variant<std::monostate, std::filesystem::path, CodeLocation, ModuleLocation, ImportLocation>;

/// @brief An expected input or execution error with context that can be shown to the user.
class ProgramError final : public std::runtime_error {
 public:
  explicit ProgramError(std::string reason, LegacyLocation location = {});

  const std::string& Reason() const noexcept { return reason_; }
  const LegacyLocation& Where() const noexcept { return location_; }

 private:
  std::string reason_;
  LegacyLocation location_;
};

/// @brief Formats a module name and its optional source line.
std::string DescribeModule(std::string_view module, std::optional<std::uint32_t> line);

/// @brief Formats an expected error for presentation.
std::string FormatError(std::string_view reason, const LegacyLocation& location);

}  // namespace lama::diagnostics
