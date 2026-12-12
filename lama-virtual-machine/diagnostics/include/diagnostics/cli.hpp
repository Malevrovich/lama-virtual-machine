#pragma once

#include <exception>
#include <filesystem>
#include <string>

namespace lama::diagnostics {

/// @brief Checks source availability once per path and formats the first CLI failure.
std::string FormatCliError(const std::exception* error, const std::filesystem::path& input, bool debug);

/// @brief Reports the current exception on stderr, including a minimal out-of-memory fallback.
int ReportFailure(const char* input, bool debug) noexcept;

}  // namespace lama::diagnostics
