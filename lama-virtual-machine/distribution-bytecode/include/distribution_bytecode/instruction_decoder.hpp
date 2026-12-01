#pragma once

#include <cstddef>
#include <span>

#include "distribution_bytecode/instruction.hpp"

namespace lama::distribution_bytecode {

/// @brief Reads one file instruction at the given code-section byte offset.
///
/// The caller supplies an instruction start; the decoder does not establish boundaries
/// by scanning earlier bytes. All operands, including closure captures, must fit in the
/// supplied section. Local targets remain byte offsets. String references are checked
/// when looked up in @ref lama::bytecode_loader::StringTable, and code targets by the consumer.
/// An EOF instruction consumes one byte; checking that it is final belongs to the caller.
///
/// @throws std::runtime_error On an out-of-range start, unknown opcode, truncated operands,
/// invalid operand encoding, negative count or unknown capture kind. The error includes
/// the starting byte offset.
DecodedInstruction DecodeInstruction(std::span<const std::byte> code, std::size_t byte_offset);

}  // namespace lama::distribution_bytecode
