#pragma once

#include <span>

namespace lama::bytecode_runner {

/// @brief Runs the main module once after initializing each file dependency in import order.
/// The first argument is the bytecode path. All arguments are NUL-terminated strings and appear
/// verbatim in sysargs, including the path. VM options are excluded.
void RunBytecode(std::span<char*> arguments);

}  // namespace lama::bytecode_runner
