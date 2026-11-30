#pragma once

#include <cstdint>

#include "distribution_bytecode/instructions/operands.hpp"

namespace lama::distribution_bytecode::op {

struct Binary {
  enum class Kind { kAdd, kSub, kMul, kDiv, kMod, kLt, kLe, kGt, kGe, kEq, kNe, kAnd, kOr };
  Kind kind{};
};

struct Const {
  std::int32_t value{};
};

struct StringLiteral {
  StringRef value;
};

struct Sexp {
  StringRef tag;
  std::uint32_t field_count{};
};

/** @brief Builds an array from the specified number of stack elements. */
struct Barray {
  std::uint32_t length{};
};

/** @brief Loads an indexed element of an aggregate. */
struct Elem {};

/** @brief Stores an indexed element of an aggregate and leaves the value on the stack. */
struct Sta {};

struct Load {
  VariableRef source;
};

struct Store {
  VariableRef destination;
};

struct Drop {};

struct Dup {};

struct Swap {};

}  // namespace lama::distribution_bytecode::op
