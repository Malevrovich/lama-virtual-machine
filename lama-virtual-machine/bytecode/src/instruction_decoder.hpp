#pragma once

#include <cstddef>
#include <span>

#include "bytecode/instruction_sequence.hpp"

namespace lama::bytecode {

InstructionSequence DecodeInstructions(std::span<const std::byte> code);

}  // namespace lama::bytecode
