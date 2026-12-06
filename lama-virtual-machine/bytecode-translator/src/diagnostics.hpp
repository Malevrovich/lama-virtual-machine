#pragma once

#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace lama::bytecode_translator::detail {

inline std::string DescribeCodeOffset(std::size_t offset, std::string_view reason) {
  return std::format("code at 0x{:08x}: {}", offset, reason);
}

[[noreturn]] inline void FailAtCodeOffset(std::size_t offset, std::string_view reason) {
  throw std::runtime_error(DescribeCodeOffset(offset, reason));
}

[[noreturn]] inline void FailInModule(std::string_view module, std::optional<std::uint32_t> line,
                                      std::string_view reason) {
  if (line) throw std::runtime_error(std::format("module '{}', line {}: {}", module, *line, reason));
  throw std::runtime_error(std::format("module '{}': {}", module, reason));
}

}  // namespace lama::bytecode_translator::detail
