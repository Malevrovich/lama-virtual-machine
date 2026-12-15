#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace lama::code {

/// @brief Argument counts accepted by a function. Replacements must preserve the entire contract.
class Arity {
 public:
  static constexpr Arity Exact(std::uint32_t count) noexcept { return {count, false}; }
  static constexpr Arity AtLeast(std::uint32_t minimum) noexcept { return {minimum, true}; }

  constexpr bool Accepts(std::size_t count) const noexcept { return variadic_ ? count >= minimum_ : count == minimum_; }
  constexpr bool operator==(const Arity&) const noexcept = default;
  std::string Describe() const;

 private:
  constexpr Arity(std::uint32_t minimum, bool variadic) noexcept : minimum_(minimum), variadic_(variadic) {}

  std::uint32_t minimum_;
  bool variadic_;
};

inline std::string Arity::Describe() const {
  const auto count = std::to_string(minimum_);
  return variadic_ ? "at least " + count : count;
}

}  // namespace lama::code
