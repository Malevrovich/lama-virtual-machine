#pragma once

#include <filesystem>
#include <set>
#include <string>

#include "diagnostics/error.hpp"

namespace lama::diagnostics {

struct FormatOptions {
  bool debug{};
  /// @brief Readable .lama siblings identified by the CLI before formatting.
  std::set<std::filesystem::path> sources;
};

/// @brief Formats a complete diagnostic without filesystem access or a trailing newline.
std::string FormatError(const Error& error, const FormatOptions& options = {});

}  // namespace lama::diagnostics
