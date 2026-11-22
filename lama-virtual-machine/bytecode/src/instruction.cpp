#include "bytecode/instruction.hpp"

#include <utility>

namespace lama::bytecode {

Instruction::Instruction(Operation operation) : operation_(std::move(operation)) {}

}  // namespace lama::bytecode
