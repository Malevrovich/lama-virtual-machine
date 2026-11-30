#pragma once

#include <cstddef>
#include <variant>

#include "distribution_bytecode/operands.hpp"

namespace lama::dumper {

using distribution_bytecode::ArgumentSlot;
using distribution_bytecode::CaptureList;
using distribution_bytecode::CaptureSlot;
using distribution_bytecode::ExternalSymbol;
using distribution_bytecode::GlobalSlot;
using distribution_bytecode::LocalSlot;
using distribution_bytecode::StringRef;
using distribution_bytecode::VariableRef;

/// @brief Index in the owning @ref lama::dumper::InstructionSequence.
struct InstructionIndex {
  std::size_t index{};
};

using FunctionRef = std::variant<InstructionIndex, ExternalSymbol>;

}  // namespace lama::dumper
