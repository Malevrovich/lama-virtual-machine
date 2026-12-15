#pragma once

#include <filesystem>
#include <span>

namespace lama::bytecode_runner {

/// @brief Runs the main module once after initializing each file dependency in import order.
/// The first argument is the bytecode path. All arguments are NUL-terminated strings and appear
/// verbatim in sysargs, including the path. VM options are excluded.
/// Imports are sought beside the main module first, then in include_paths in order.
void RunBytecode(std::span<char*> arguments, std::span<const std::filesystem::path> include_paths = {});

}  // namespace lama::bytecode_runner
