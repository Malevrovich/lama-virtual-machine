#pragma once

#include <cstdint>
#include <vector>

#include "bytecode/instructions/control_flow.hpp"
#include "bytecode/instructions/patterns.hpp"
#include "bytecode/instructions/values.hpp"
#include "dumper/instructions/operands.hpp"

namespace lama::dumper::op {

using bytecode::op::Barray;
using bytecode::op::Begin;
using bytecode::op::BeginClosure;
using bytecode::op::Binary;
using bytecode::op::CallClosure;
using bytecode::op::Const;
using bytecode::op::Drop;
using bytecode::op::Dup;
using bytecode::op::Elem;
using bytecode::op::End;
using bytecode::op::Eof;
using bytecode::op::Line;
using bytecode::op::Load;
using bytecode::op::Sexp;
using bytecode::op::Sta;
using bytecode::op::Store;
using bytecode::op::StringLiteral;
using bytecode::op::Swap;
namespace pattern = bytecode::op::pattern;

struct Jump {
  using Condition = bytecode::op::Jump::Condition;
  Condition condition{};
  InstructionIndex target;
};

struct Call {
  FunctionRef target;
  std::uint32_t argument_count{};
};

struct Closure {
  FunctionRef target;
  std::vector<VariableRef> captures;
};

}  // namespace lama::dumper::op
