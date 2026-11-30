#pragma once

#include <cstdint>

#include "distribution_bytecode/instructions/operands.hpp"

namespace lama::distribution_bytecode::op::pattern {

/**
 * @brief Tests the top value's kind. The @ref lama::distribution_bytecode::op::pattern::Pattern::Kind::kStrCmp
 * variant compares two stack values for string equality.
 */
struct Pattern {
  enum class Kind { kStrCmp, kString, kArray, kSexp, kBoxed, kUnboxed, kClosure };
  Kind kind{};
};

/// @brief Tests whether the top value is an S-expression with the given tag and field count.
struct Tag {
  StringRef tag;
  std::uint32_t field_count{};
};

/// @brief Tests whether the top value is an array of exactly this length.
struct Array {
  std::uint32_t length{};
};

/// @brief Reports a match failure at the given source position using the top stack value.
struct Fail {
  std::int32_t line{};
  std::int32_t column{};
  bool keep_value{};  ///< Whether the failing value stays on the operand stack.
};

}  // namespace lama::distribution_bytecode::op::pattern
