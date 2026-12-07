#pragma once

#include <exception>
#include <filesystem>
#include <format>
#include <string>
#include <variant>

#include "diagnostics/program_error.hpp"

namespace lama::cli {

inline std::string FormatCliError(const std::exception* error, const std::filesystem::path& input) {
  if (const auto* expected = dynamic_cast<const diagnostics::ProgramError*>(error)) {
    auto message = diagnostics::FormatError(expected->Reason(), expected->Where());
    if (std::holds_alternative<std::monostate>(expected->Where()) ||
        std::holds_alternative<diagnostics::CodeLocation>(expected->Where())) {
      return diagnostics::FormatError(message, input);
    }
    return message;
  }
  return std::format("internal VM error while processing '{}'", input.string());
}

}  // namespace lama::cli
