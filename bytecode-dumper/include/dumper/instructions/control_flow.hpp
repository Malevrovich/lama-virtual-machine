#pragma once

#include <cstdint>
#include <vector>

#include "distribution_bytecode/instructions/control_flow.hpp"
#include "distribution_bytecode/instructions/patterns.hpp"
#include "distribution_bytecode/instructions/values.hpp"
#include "dumper/instructions/operands.hpp"

namespace lama::dumper::op {

using distribution_bytecode::op::Barray;
using distribution_bytecode::op::Begin;
using distribution_bytecode::op::BeginClosure;
using distribution_bytecode::op::Binary;
using distribution_bytecode::op::CallClosure;
using distribution_bytecode::op::Const;
using distribution_bytecode::op::Drop;
using distribution_bytecode::op::Dup;
using distribution_bytecode::op::Elem;
using distribution_bytecode::op::End;
using distribution_bytecode::op::Eof;
using distribution_bytecode::op::Line;
using distribution_bytecode::op::Load;
using distribution_bytecode::op::Sexp;
using distribution_bytecode::op::Sta;
using distribution_bytecode::op::Store;
using distribution_bytecode::op::StringLiteral;
using distribution_bytecode::op::Swap;
namespace pattern = distribution_bytecode::op::pattern;

struct Jump {
  using Condition = distribution_bytecode::op::Jump::Condition;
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
