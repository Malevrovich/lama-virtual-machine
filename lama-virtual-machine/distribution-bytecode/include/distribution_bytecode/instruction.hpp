#pragma once

#include <cstddef>
#include <variant>

#include "distribution_bytecode/instructions/control_flow.hpp"
#include "distribution_bytecode/instructions/patterns.hpp"
#include "distribution_bytecode/instructions/values.hpp"

namespace lama::distribution_bytecode {

using Operation = std::variant<op::Binary, op::pattern::Pattern, op::Sta, op::End, op::Drop, op::Dup, op::Swap,
                               op::Elem, op::Eof, op::Const, op::StringLiteral, op::Sexp, op::pattern::Tag, op::Load,
                               op::Store, op::Jump, op::Begin, op::BeginClosure, op::Closure, op::CallClosure, op::Call,
                               op::pattern::Array, op::Barray, op::pattern::Fail, op::Line>;

/**
 * @brief One decoded file instruction with byte offsets relative to the code section.
 *
 * Local targets remain @ref lama::distribution_bytecode::CodeOffset values. Decoding does not
 * check instruction boundaries or function semantics and does not resolve symbols.
 */
struct DecodedInstruction {
  std::size_t byte_offset{};
  std::size_t next_offset{};  ///< First byte after this instruction, including all captures.
  Operation operation;
};

}  // namespace lama::distribution_bytecode
