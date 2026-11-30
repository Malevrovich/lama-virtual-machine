#pragma once

#include <cstdint>
#include <variant>
#include <vector>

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

/** @brief Function target: a nonnegative code offset or a negative external-name reference. */
using FunctionRef = std::variant<CodeOffset, ExternalSymbol>;

/// @brief A global slot or an external name, encoded as one signed int32.
using GlobalRef = std::variant<GlobalSlot, ExternalSymbol>;

/// @brief Kind byte preceding each capture reference in the file.
enum class VariableKind : std::uint8_t { kGlobal = 0, kLocal = 1, kArgument = 2, kCapture = 3 };

/**
 * @brief Source of one captured value; encoded as a kind byte followed by a signed int32.
 *
 * Wire tags use @ref lama::distribution_bytecode::VariableKind, not variant alternative indices.
 */
using VariableRef = std::variant<GlobalSlot, ExternalSymbol, LocalSlot, ArgumentSlot, CaptureSlot>;

/**
 * @brief Capture references in file order, prefixed with a nonnegative int32 count.
 *
 * Each element occupies five file bytes. The count is represented by the vector's size.
 */
using CaptureList = std::vector<VariableRef>;

}  // namespace lama::distribution_bytecode
