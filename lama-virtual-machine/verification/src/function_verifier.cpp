#include "verification/function_verifier.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <variant>

#include "code/functions/function_body.hpp"
#include "code/functions/function_table.hpp"
#include "code/functions/function_update.hpp"
#include "code/functions/native_function.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/program_context.hpp"
#include "code/storage/instruction_map.hpp"
#include "diagnostics/error.hpp"
#include "function_batch_verifier.hpp"
#include "verifiers/call_verifier.hpp"
#include "verifiers/eof_verifier.hpp"
#include "verifiers/jump_verifier.hpp"
#include "verifiers/literal_verifier.hpp"
#include "verifiers/slot_verifier.hpp"
#include "verifiers/structure_verifier.hpp"

namespace lama::code::detail {

FunctionVerifier::FunctionVerifier(ProgramContext context) : context_(context) {}

void FunctionVerifier::Verify(std::span<const FunctionUpdate> updates) {
  pending_.reserve(updates.size());

  const auto for_each_update = [&](auto check) {
    for (const auto& update : updates) {
      try {
        check(update);
      } catch (diagnostics::Error& error) {
        error.AddFrame<BodyOffset>(diagnostics::Stage::kVerification,
                                   [&](auto offset) { return GetLocation(update, offset); });
        throw;
      }
    }
  };

  for_each_update([&](const FunctionUpdate& update) { CheckUpdate(update); });
  for_each_update([&](const FunctionUpdate& update) {
    if (const auto* body = std::get_if<FunctionBody>(&update.target)) CheckInstructions(*body);
  });
}

diagnostics::Location FunctionVerifier::GetLocation(const FunctionUpdate& update,
                                                    std::optional<BodyOffset> offset) const {
  diagnostics::Location at{.executable = offset};
  const auto* body = std::get_if<FunctionBody>(&update.target);
  const auto* map = body && body->Owner() == update.function ? &body->Positions() : nullptr;
  const auto entry = map ? map->SourceAt(FunctionBody::kEntryOffset) : std::nullopt;
  at.function = context_.functions.Describe(update.function, entry);
  if (map && offset) at.source = map->SourceAt(*offset);
  return at;
}

void FunctionVerifier::CheckInstructions(const FunctionBody& body) const {
  const auto bytes = body.Bytes();
  const auto argument_count = context_.functions.GetArgumentCount(body.Owner());
  // clang-format off
  VisitInstructions<true>(
      bytes, context_.Operations(),
      StructureVerifier{bytes.size(), argument_count},
      EofVerifier{},
      SlotVerifier{context_.allocated_global_count},
      JumpVerifier{body.Positions()},
      LiteralVerifier{context_.literals},
      CallVerifier{*this});
  // clang-format on
}

void FunctionVerifier::CheckUpdate(const FunctionUpdate& update) {
  const auto argument_count = context_.functions.GetArgumentCount(update.function);
  const auto* body = std::get_if<FunctionBody>(&update.target);
  if (body) {
    if (body->Owner() != update.function) {
      throw diagnostics::Error("body belongs to FunctionId {}", body->Owner().value);
    }
  } else {
    const auto& native = std::get<NativeFunction>(update.target);
    if (native.adapter == nullptr) throw diagnostics::Error("native function requires an adapter");
    if (native.argument_count != argument_count) {
      throw diagnostics::Error("native target has the wrong argument count (expected {}, got {})", argument_count,
                               native.argument_count);
    }
  }
  if (!pending_.emplace(update.function.value, body).second) throw diagnostics::Error("duplicate update");
}

}  // namespace lama::code::detail

namespace lama::code {

void VerifyFunctionUpdates(ProgramContext context, std::span<const FunctionUpdate> updates) {
  detail::FunctionVerifier(context).Verify(updates);
}

}  // namespace lama::code
