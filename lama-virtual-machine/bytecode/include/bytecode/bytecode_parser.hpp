#pragma once

#include <filesystem>

#include "bytecode/bytecode_file.hpp"

namespace lama {

/**
 * @brief Loads a Lama bytecode file and checks its structure.
 *
 * - The 24-byte header has `LaMa` magic, version 1, and nonnegative
 *   sizes and counts.
 * - The declared sections fit in the file and the code section is nonempty.
 * - Import and public symbol name offsets are within the string table.
 * - Public symbol flags are `0` (function) or `1` (global). Function offsets
 *   are in `[0, code_size - 1)`, and global indices are in `[0, globals_count)`.
 * - The code section ends with `0xFF`.
 *
 * @param path Input .bc file path.
 * @return Bytecode with the code section preserved as raw bytes.
 * @throws std::runtime_error On I/O errors or malformed bytecode.
 */
BytecodeFile LoadBytecodeFile(const std::filesystem::path& path);

/**
 * @brief Writes a Lama bytecode file, replacing any existing output file.
 *
 * @param path Output .bc file path.
 * @param file A valid bytecode file to serialize.
 * @throws std::runtime_error On I/O errors.
 */
void SaveBytecodeFile(const std::filesystem::path& path,
                      const BytecodeFile& file);

}  // namespace lama
