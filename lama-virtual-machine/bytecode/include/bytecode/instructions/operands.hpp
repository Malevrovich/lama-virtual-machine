#pragma once

#include <cstddef>
#include <cstdint>
#include <variant>

namespace lama::bytecode {

/** @brief Byte offset into the string table, possibly within a stored string. */
struct StringRef {
  std::uint32_t byte_offset{};
};

/// @brief Index of an instruction in the owning @ref lama::bytecode::InstructionSequence.
struct InstructionIndex {
  std::size_t index{};
};

struct GlobalSlot {
  std::uint32_t index{};
};

struct LocalSlot {
  std::uint32_t index{};
};

struct ArgumentSlot {
  std::uint32_t index{};
};

struct CaptureSlot {
  std::uint32_t index{};
};

struct ExternalSymbol {
  StringRef name;
};

using FunctionRef = std::variant<InstructionIndex, ExternalSymbol>;

using VariableRef = std::variant<GlobalSlot, ExternalSymbol, LocalSlot, ArgumentSlot, CaptureSlot>;

}  // namespace lama::bytecode
