#pragma once

#include <cstdint>
#include <string_view>

#include "distribution_bytecode/opcode.hpp"
#include "distribution_bytecode/operands.hpp"

namespace lama::distribution_bytecode::op::pattern {

struct IsStrCmp {
  static constexpr Opcode opcode = Opcode::kPattStrCmp;
  static constexpr std::string_view mnemonic = "PATT_STR_CMP";
};

struct IsString {
  static constexpr Opcode opcode = Opcode::kPattString;
  static constexpr std::string_view mnemonic = "PATT_STRING";
};

struct IsArray {
  static constexpr Opcode opcode = Opcode::kPattArray;
  static constexpr std::string_view mnemonic = "PATT_ARRAY";
};

struct IsSexp {
  static constexpr Opcode opcode = Opcode::kPattSexp;
  static constexpr std::string_view mnemonic = "PATT_SEXP";
};

struct IsBoxed {
  static constexpr Opcode opcode = Opcode::kPattBoxed;
  static constexpr std::string_view mnemonic = "PATT_BOXED";
};

struct IsUnboxed {
  static constexpr Opcode opcode = Opcode::kPattUnboxed;
  static constexpr std::string_view mnemonic = "PATT_UNBOXED";
};

struct IsClosure {
  static constexpr Opcode opcode = Opcode::kPattClosure;
  static constexpr std::string_view mnemonic = "PATT_CLOSURE";
};

/// @brief Tests an S-expression tag and field count.
struct Tag {
  static constexpr Opcode opcode = Opcode::kTag;
  static constexpr std::string_view mnemonic = "TAG";

  StringRef tag;
  std::uint32_t field_count{};
};

/// @brief Tests an exact array length.
struct Array {
  static constexpr Opcode opcode = Opcode::kArray;
  static constexpr std::string_view mnemonic = "ARRAY";

  std::uint32_t length{};
};

/// @brief Reports a match failure at the given source position.
struct Fail {
  static constexpr Opcode opcode = Opcode::kFail;
  static constexpr std::string_view mnemonic = "FAIL";
  static constexpr bool keep_value = false;

  std::int32_t line{};
  std::int32_t column{};
};

/// @brief Reports a match failure at the given source position.
struct FailKeep {
  static constexpr Opcode opcode = Opcode::kFailKeep;
  static constexpr std::string_view mnemonic = "FAIL_KEEP";
  static constexpr bool keep_value = true;

  std::int32_t line{};
  std::int32_t column{};
};

}  // namespace lama::distribution_bytecode::op::pattern
