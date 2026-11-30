#pragma once

#include <cstddef>
#include <cstdint>
#include <variant>

namespace lama::distribution_bytecode {

/** @brief Byte offset into the string table, possibly within a stored string. */
struct StringRef {
  std::uint32_t byte_offset{};
};

/** @brief Byte offset from the start of the owning @ref lama::BytecodeModule::code section. */
struct CodeOffset {
  std::uint32_t byte_offset{};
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

using FunctionRef = std::variant<CodeOffset, ExternalSymbol>;

using VariableRef = std::variant<GlobalSlot, ExternalSymbol, LocalSlot, ArgumentSlot, CaptureSlot>;

}  // namespace lama::distribution_bytecode
