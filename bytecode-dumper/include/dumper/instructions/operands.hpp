#pragma once

#include <cstddef>
#include <variant>

#include "bytecode/instructions/operands.hpp"

namespace lama::dumper {

using bytecode::ArgumentSlot;
using bytecode::CaptureSlot;
using bytecode::ExternalSymbol;
using bytecode::GlobalSlot;
using bytecode::LocalSlot;
using bytecode::StringRef;
using bytecode::VariableRef;

/// @brief Index in the owning @ref lama::dumper::InstructionSequence.
struct InstructionIndex {
  std::size_t index{};
};

using FunctionRef = std::variant<InstructionIndex, ExternalSymbol>;

}  // namespace lama::dumper
