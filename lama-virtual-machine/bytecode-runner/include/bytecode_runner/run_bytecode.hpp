#pragma once

#include <filesystem>
#include <span>

#include "code/values/value.hpp"

namespace lama::bytecode_runner {

/// @brief Runs the main module once after initializing each file dependency in import order.
/// Uses the supplied arguments for the main entry and for dependencies with nonzero-arity entries.
void RunBytecode(const std::filesystem::path& path, std::span<const execution::Value> arguments);

}  // namespace lama::bytecode_runner
