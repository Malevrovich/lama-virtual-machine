#pragma once

#include <cstdint>
#include <vector>

#include "distribution_bytecode/instructions/operands.hpp"

namespace lama::distribution_bytecode::op {

struct Jump {
  enum class Condition { kAlways, kZero, kNonzero };
  Condition condition{};
  CodeOffset target;
};

struct Begin {
  std::uint32_t argument_count{};
  std::uint32_t local_count{};
};

struct BeginClosure {
  std::uint32_t argument_count{};
  std::uint32_t local_count{};
  std::uint32_t capture_count{};
};

struct Closure {
  FunctionRef target;
  std::vector<VariableRef> captures;
};

struct Call {
  FunctionRef target;
  std::uint32_t argument_count{};
};

struct CallClosure {
  std::uint32_t argument_count{};
};

struct End {};

struct Line {
  std::int32_t number{};
};

struct Eof {};

}  // namespace lama::distribution_bytecode::op
