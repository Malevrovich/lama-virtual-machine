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
#include "verifiers/closure_verifier.hpp"
#include "verifiers/eof_verifier.hpp"
#include "verifiers/jump_verifier.hpp"
#include "verifiers/literal_verifier.hpp"
#include "verifiers/slot_bounds.hpp"
#include "verifiers/slot_verifier.hpp"
#include "verifiers/structure_verifier.hpp"

namespace lama::code::detail {

FunctionVerifier::FunctionVerifier(ProgramContext context, std::span<std::uint32_t> update_indices) noexcept
    : context_(context), update_indices_(update_indices) {}

void FunctionVerifier::Verify(std::span<const FunctionUpdate> updates) {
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

  indexed_ = {};
  for_each_update([&](const FunctionUpdate& update) {
    CheckUpdate(update);
    if (FindPending(update.function)) throw diagnostics::Error("duplicate update");

    // Distinct registered IDs bound the prefix length by the u32 function capacity.
    update_indices_[update.function.value] = static_cast<std::uint32_t>(indexed_.size());
    indexed_ = updates.first(indexed_.size() + 1);
  });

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
  const auto& signature = context_.functions.GetSignature(body.Owner());
  const SlotBounds slots{context_.allocated_global_count, context_.native_globals.size()};

  // clang-format off
  VisitInstructions<true>(
      bytes, context_.Operations(),
      StructureVerifier{bytes.size(), signature},
      EofVerifier{},
      SlotVerifier{slots},
      JumpVerifier{body.Positions()},
      LiteralVerifier{context_.literals},
      CallVerifier{*this},
      ClosureVerifier{*this, slots});
  // clang-format on
}

void FunctionVerifier::CheckUpdate(const FunctionUpdate& update) const {
  const auto& signature = context_.functions.GetSignature(update.function);
  const auto* body = std::get_if<FunctionBody>(&update.target);
  if (body) {
    if (body->Owner() != update.function) {
      throw diagnostics::Error("body belongs to FunctionId {}", body->Owner().value);
    }
  } else {
    const auto& native = std::get<NativeFunction>(update.target);
    if (native.adapter == nullptr) throw diagnostics::Error("native function requires an adapter");
    if (!signature.AllowsDirectCall()) throw diagnostics::Error("native target cannot replace a closure entry");
    if (native.arity != signature.arity) {
      throw diagnostics::Error("native target changes arity from {} to {}", signature.arity.Describe(),
                               native.arity.Describe());
    }
  }
}

const FunctionUpdate* FunctionVerifier::FindPending(FunctionId function) const noexcept {
  // A previous batch may have left any index here. Only the current prefix can confirm membership.
  const auto index = update_indices_[function.value];
  if (index >= indexed_.size() || indexed_[index].function != function) return nullptr;
  return &indexed_[index];
}

}  // namespace lama::code::detail

namespace lama::code {

void VerifyFunctionUpdates(ProgramContext context, std::span<const FunctionUpdate> updates) {
  detail::FunctionVerifier(context, context.functions.update_indices_).Verify(updates);
}

}  // namespace lama::code
