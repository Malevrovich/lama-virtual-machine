#pragma once

#include <filesystem>
#include <span>

#include "code/values/value.hpp"

namespace lama::cli {

/// @brief Runs the main module once after initializing each file dependency in import order.
void RunBytecode(const std::filesystem::path& path, std::span<const execution::Value> arguments);

}  // namespace lama::cli
