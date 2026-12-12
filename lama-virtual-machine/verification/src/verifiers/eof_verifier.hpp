#pragma once

namespace lama::code {

struct InstructionView;

namespace detail {

struct EofVerifier {
  void Visit(const InstructionView& instruction) const;
};

}  // namespace detail
}  // namespace lama::code
