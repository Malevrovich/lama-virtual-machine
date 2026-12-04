#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

#include "execution/code/code_store.hpp"

namespace lama::execution::detail {

/// @brief Throws a function error at a body-relative cursor after the offending instruction, preserving source context.
[[noreturn]] inline void FailFunctionAt(const CodeStore& code, const FunctionCode& function, std::size_t cursor,
                                        std::string_view message) {
  const CodeIndex position{function.entry_ip.value + static_cast<std::uint32_t>(cursor)};
  std::string location =
      "FunctionId " + std::to_string(function.owner.value) + ", IP " + std::to_string(position.value);
  if (const auto source = code.GetSourcePositionBefore(function.entry_ip, position)) {
    location += ", " + source->module + " byte " + std::to_string(source->byte_offset);
    if (source->line) location += " line " + std::to_string(*source->line);
  }
  throw std::runtime_error(location + ": " + std::string(message));
}

}  // namespace lama::execution::detail
