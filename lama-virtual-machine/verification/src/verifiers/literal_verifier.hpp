#pragma once

namespace lama::code {

struct InstructionView;
class LiteralPool;

namespace detail {

/// @brief Checks literal IDs and the byte offset of STRING_SUFFIX before publication.
struct LiteralVerifier {
  const LiteralPool& literals;

  void Visit(const InstructionView& instruction) const;
};

}  // namespace detail
}  // namespace lama::code
