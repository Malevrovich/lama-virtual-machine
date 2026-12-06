#pragma once

#include <cstdint>
#include <string_view>

#include "distribution_bytecode/opcode.hpp"
#include "distribution_bytecode/operands.hpp"

namespace lama::distribution_bytecode::op {

enum class JumpCondition { kAlways, kZero, kNonzero };

struct Jump {
  static constexpr Opcode opcode = Opcode::kJmp;
  static constexpr std::string_view mnemonic = "JMP";
  static constexpr auto condition = JumpCondition::kAlways;

  CodeOffset target;
};

struct JumpZero {
  static constexpr Opcode opcode = Opcode::kCjmpZ;
  static constexpr std::string_view mnemonic = "CJMP_Z";
  static constexpr auto condition = JumpCondition::kZero;

  CodeOffset target;
};

struct JumpNonzero {
  static constexpr Opcode opcode = Opcode::kCjmpNz;
  static constexpr std::string_view mnemonic = "CJMP_NZ";
  static constexpr auto condition = JumpCondition::kNonzero;

  CodeOffset target;
};

struct Begin {
  static constexpr Opcode opcode = Opcode::kBegin;
  static constexpr std::string_view mnemonic = "BEGIN";

  std::uint32_t argument_count{};
  std::uint32_t local_count{};
};

struct BeginClosure {
  static constexpr Opcode opcode = Opcode::kBeginClosure;
  static constexpr std::string_view mnemonic = "BEGIN_CLOSURE";

  std::uint32_t argument_count{};
  std::uint32_t local_count{};
  std::uint32_t capture_count{};
};

struct Closure {
  static constexpr Opcode opcode = Opcode::kClosure;
  static constexpr std::string_view mnemonic = "CLOSURE";

  FunctionRef target;
  CaptureList captures;
};

struct Call {
  static constexpr Opcode opcode = Opcode::kCall;
  static constexpr std::string_view mnemonic = "CALL";

  FunctionRef target;
  std::uint32_t argument_count{};
};

struct CallClosure {
  static constexpr Opcode opcode = Opcode::kCallC;
  static constexpr std::string_view mnemonic = "CALLC";

  std::uint32_t argument_count{};
};

struct Line {
  static constexpr Opcode opcode = Opcode::kLine;
  static constexpr std::string_view mnemonic = "LINE";

  std::uint32_t number{};
};

struct End {
  static constexpr Opcode opcode = Opcode::kEnd;
  static constexpr std::string_view mnemonic = "END";
};

struct Eof {
  static constexpr Opcode opcode = Opcode::kEof;
  static constexpr std::string_view mnemonic = "EOF";
};

}  // namespace lama::distribution_bytecode::op
