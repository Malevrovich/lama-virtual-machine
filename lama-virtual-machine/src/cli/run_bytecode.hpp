#pragma once

#include <filesystem>
#include <span>

#include "execution/values/value.hpp"

namespace lama::cli {

/// @brief Loads the module and its file imports and runs the main module's entry.
[[noreturn]] void RunBytecode(const std::filesystem::path& path, std::span<const execution::Value> arguments,
                              void (*on_finished)(const execution::Value&));

}  // namespace lama::cli
