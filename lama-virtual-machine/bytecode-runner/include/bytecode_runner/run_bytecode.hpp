#pragma once

#include <filesystem>

namespace lama::bytecode_runner {

/// @brief Runs the main module once after initializing each file dependency in import order.
void RunBytecode(const std::filesystem::path& path);

}  // namespace lama::bytecode_runner
