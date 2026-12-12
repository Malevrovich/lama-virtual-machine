#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>

#include "code/identifiers.hpp"
#include "code/program_context.hpp"

namespace lama::code {

class FunctionBody;
struct FunctionUpdate;
struct SourcePosition;

namespace detail {

/// @brief Verifies one batch of updates before any code is placed.
class FunctionVerifier {
 public:
  explicit FunctionVerifier(ProgramContext context);

  void Verify(std::span<const FunctionUpdate> updates);

 private:
  struct CallVerifier;
  struct EofVerifier;

  struct Signature {
    std::uint32_t argument_count;
    const FunctionBody* pending_body{};
    std::optional<CodeIndex> published_entry;
  };

  void CheckUpdate(const FunctionUpdate& update);

  void CheckInstructions(const FunctionBody& body) const;

  std::optional<Signature> FindTarget(FunctionId target) const;
  std::optional<SourcePosition> EntrySource(const Signature& signature) const;
  std::string DescribeTarget(FunctionId target, const Signature& signature) const;
  [[noreturn]] static void FailAt(const FunctionBody& body, std::size_t offset, std::string_view message);

  const ProgramContext context_;
  std::unordered_map<std::uint32_t, const FunctionBody*> pending_;
};

}  // namespace detail
}  // namespace lama::code
