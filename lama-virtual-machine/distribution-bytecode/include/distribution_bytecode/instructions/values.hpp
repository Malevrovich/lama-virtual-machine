#pragma once

#include <cstdint>
#include <string_view>

#include "distribution_bytecode/opcode.hpp"
#include "distribution_bytecode/operands.hpp"

namespace lama::distribution_bytecode::op {

/// @brief Stores an indexed aggregate element and leaves the value on the stack.
struct Sta {
  static constexpr Opcode opcode = Opcode::kSta;
  static constexpr std::string_view mnemonic = "STA";
};

struct Drop {
  static constexpr Opcode opcode = Opcode::kDrop;
  static constexpr std::string_view mnemonic = "DROP";
};

struct Dup {
  static constexpr Opcode opcode = Opcode::kDup;
  static constexpr std::string_view mnemonic = "DUP";
};

struct Swap {
  static constexpr Opcode opcode = Opcode::kSwap;
  static constexpr std::string_view mnemonic = "SWAP";
};

/// @brief Loads an indexed aggregate element.
struct Elem {
  static constexpr Opcode opcode = Opcode::kElem;
  static constexpr std::string_view mnemonic = "ELEM";
};

struct Const {
  static constexpr Opcode opcode = Opcode::kConst;
  static constexpr std::string_view mnemonic = "CONST";

  std::int32_t value{};
};

struct StringLiteral {
  static constexpr Opcode opcode = Opcode::kString;
  static constexpr std::string_view mnemonic = "STRING";

  StringRef value;
};

struct Sexp {
  static constexpr Opcode opcode = Opcode::kSexp;
  static constexpr std::string_view mnemonic = "SEXP";

  StringRef tag;
  std::uint32_t field_count{};
};

/// @brief Builds an array from length stack elements; unlike the array pattern test.
struct Barray {
  static constexpr Opcode opcode = Opcode::kBarray;
  static constexpr std::string_view mnemonic = "BARRAY";

  std::uint32_t length{};
};

}  // namespace lama::distribution_bytecode::op
