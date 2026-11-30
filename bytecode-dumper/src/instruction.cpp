#include "dumper/instruction.hpp"

#include <utility>

namespace lama::dumper {

Instruction::Instruction(Operation operation) noexcept(std::is_nothrow_move_constructible_v<Operation>)
    : operation_(std::move(operation)) {}

}  // namespace lama::dumper
