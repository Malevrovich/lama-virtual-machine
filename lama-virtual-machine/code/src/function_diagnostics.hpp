#pragma once

#include <cstddef>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>

#include "code/code/code_store.hpp"

namespace lama::execution::detail {

/// @brief Throws a function error at a body-relative cursor after the offending instruction, preserving source context.
[[noreturn]] inline void FailFunctionAt(const CodeStore& code, const FunctionCode& function, std::size_t cursor,
                                        std::string_view message) {
  const CodeIndex position{function.entry_ip.value + static_cast<std::uint32_t>(cursor)};
  if (const auto source = code.GetSourcePositionBefore(function.entry_ip, position)) {
    throw std::runtime_error(diagnostics::FormatError(message, ToDiagnosticLocation(*source)));
  }
  throw std::runtime_error(std::format("FunctionId {}, IP {}: {}", function.owner.value, position.value, message));
}

}  // namespace lama::execution::detail
