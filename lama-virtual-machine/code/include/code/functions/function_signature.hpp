#pragma once

#include <cstdint>
#include <variant>

#include "code/functions/arity.hpp"

namespace lama::code {

/// @brief A directly callable function. Its closure, if constructed, has no captures.
struct PlainEntry {
  bool operator==(const PlainEntry&) const = default;
};

/// @brief An entry that requires a closure object, even when its capture count is zero.
struct ClosureEntry {
  std::uint32_t capture_count;
  bool operator==(const ClosureEntry&) const = default;
};

using EntryKind = std::variant<PlainEntry, ClosureEntry>;

/// @brief The contract shared by all published targets of a function ID.
struct FunctionSignature {
  Arity arity;
  EntryKind entry{};

  bool AllowsDirectCall() const noexcept { return std::holds_alternative<PlainEntry>(entry); }
  std::uint32_t CaptureCount() const noexcept;
  bool operator==(const FunctionSignature&) const = default;
};

inline std::uint32_t FunctionSignature::CaptureCount() const noexcept {
  const auto* closure = std::get_if<ClosureEntry>(&entry);
  return closure ? closure->capture_count : 0;
}

}  // namespace lama::code
