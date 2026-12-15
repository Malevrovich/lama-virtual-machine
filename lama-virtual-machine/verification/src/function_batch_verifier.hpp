#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>

#include "code/functions/function_signature.hpp"
#include "code/identifiers.hpp"
#include "code/program_context.hpp"
#include "code/storage/instruction_map.hpp"

namespace lama::code {

class FunctionBody;
struct FunctionUpdate;

namespace detail {

/// @brief Verifies one batch of updates before any code is placed.
class FunctionVerifier {
 public:
  explicit FunctionVerifier(ProgramContext context);

  void Verify(std::span<const FunctionUpdate> updates);

 private:
  struct CallVerifier;
  struct ClosureVerifier;

  struct Target {
    FunctionSignature signature;
    const FunctionBody* pending_body{};
    std::optional<CodeIndex> published_entry;
  };

  diagnostics::Location GetLocation(const FunctionUpdate& update, std::optional<BodyOffset> offset) const;
  void CheckUpdate(const FunctionUpdate& update);

  void CheckInstructions(const FunctionBody& body) const;

  Target RequireTarget(FunctionId target) const;
  std::optional<SourcePosition> EntrySource(const Target& resolved) const;
  std::string DescribeTarget(FunctionId target, const Target& resolved) const;

  const ProgramContext context_;
  std::unordered_map<std::uint32_t, const FunctionBody*> pending_;
};

}  // namespace detail
}  // namespace lama::code
