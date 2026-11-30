#pragma once

#include <string_view>

#include "distribution_bytecode/opcode.hpp"
#include "distribution_bytecode/operands.hpp"

namespace lama::distribution_bytecode::op {

struct LoadGlobal {
  static constexpr Opcode opcode = Opcode::kLdGlo;
  static constexpr std::string_view mnemonic = "LD_GLO";

  GlobalRef source;
};

struct LoadLocal {
  static constexpr Opcode opcode = Opcode::kLdLoc;
  static constexpr std::string_view mnemonic = "LD_LOC";

  LocalSlot source;
};

struct LoadArgument {
  static constexpr Opcode opcode = Opcode::kLdArg;
  static constexpr std::string_view mnemonic = "LD_ARG";

  ArgumentSlot source;
};

struct LoadCapture {
  static constexpr Opcode opcode = Opcode::kLdClo;
  static constexpr std::string_view mnemonic = "LD_CLO";

  CaptureSlot source;
};

struct StoreGlobal {
  static constexpr Opcode opcode = Opcode::kStGlo;
  static constexpr std::string_view mnemonic = "ST_GLO";

  GlobalRef destination;
};

struct StoreLocal {
  static constexpr Opcode opcode = Opcode::kStLoc;
  static constexpr std::string_view mnemonic = "ST_LOC";

  LocalSlot destination;
};

struct StoreArgument {
  static constexpr Opcode opcode = Opcode::kStArg;
  static constexpr std::string_view mnemonic = "ST_ARG";

  ArgumentSlot destination;
};

struct StoreCapture {
  static constexpr Opcode opcode = Opcode::kStClo;
  static constexpr std::string_view mnemonic = "ST_CLO";

  CaptureSlot destination;
};

}  // namespace lama::distribution_bytecode::op
