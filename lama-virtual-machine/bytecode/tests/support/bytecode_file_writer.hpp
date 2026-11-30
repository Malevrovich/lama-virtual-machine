#pragma once

#include "bytecode_file.hpp"

namespace lama {

void SaveBytecodeFile(const std::filesystem::path& path, const BytecodeFile& file);

}  // namespace lama
