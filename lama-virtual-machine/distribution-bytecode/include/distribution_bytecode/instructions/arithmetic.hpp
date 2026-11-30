#pragma once

#include <string_view>

#include "distribution_bytecode/opcode.hpp"

namespace lama::distribution_bytecode::op {

struct Add {
  static constexpr Opcode opcode = Opcode::kAdd;
  static constexpr std::string_view mnemonic = "ADD";
};

struct Sub {
  static constexpr Opcode opcode = Opcode::kSub;
  static constexpr std::string_view mnemonic = "SUB";
};

struct Mul {
  static constexpr Opcode opcode = Opcode::kMul;
  static constexpr std::string_view mnemonic = "MUL";
};

struct Div {
  static constexpr Opcode opcode = Opcode::kDiv;
  static constexpr std::string_view mnemonic = "DIV";
};

struct Mod {
  static constexpr Opcode opcode = Opcode::kMod;
  static constexpr std::string_view mnemonic = "MOD";
};

struct Lt {
  static constexpr Opcode opcode = Opcode::kLt;
  static constexpr std::string_view mnemonic = "LT";
};

struct Le {
  static constexpr Opcode opcode = Opcode::kLe;
  static constexpr std::string_view mnemonic = "LE";
};

struct Gt {
  static constexpr Opcode opcode = Opcode::kGt;
  static constexpr std::string_view mnemonic = "GT";
};

struct Ge {
  static constexpr Opcode opcode = Opcode::kGe;
  static constexpr std::string_view mnemonic = "GE";
};

struct Eq {
  static constexpr Opcode opcode = Opcode::kEq;
  static constexpr std::string_view mnemonic = "EQ";
};

struct Ne {
  static constexpr Opcode opcode = Opcode::kNe;
  static constexpr std::string_view mnemonic = "NE";
};

struct And {
  static constexpr Opcode opcode = Opcode::kAnd;
  static constexpr std::string_view mnemonic = "AND";
};

struct Or {
  static constexpr Opcode opcode = Opcode::kOr;
  static constexpr std::string_view mnemonic = "OR";
};

}  // namespace lama::distribution_bytecode::op
