#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "diagnostics/program_error.hpp"

namespace lama::bytecode_translator::detail {

[[noreturn]] inline void FailAtCodeOffset(std::size_t offset, std::string_view reason) {
  throw diagnostics::ProgramError(std::string(reason), diagnostics::CodeLocation{offset});
}

[[noreturn]] inline void FailInModule(std::string_view module, std::optional<std::uint32_t> line, std::size_t offset,
                                      std::string_view reason) {
  throw diagnostics::ProgramError(std::string(reason), diagnostics::ModuleLocation{std::string(module), line, offset});
}

}  // namespace lama::bytecode_translator::detail
