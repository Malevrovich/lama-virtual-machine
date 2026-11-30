#include "dumper/instruction.hpp"

#include <utility>

namespace lama::dumper {

Instruction::Instruction(Operation operation) : operation_(std::move(operation)) {}

}  // namespace lama::dumper
