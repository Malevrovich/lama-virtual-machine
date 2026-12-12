#include "verification/function_verifier.hpp"

#include <cstdint>
#include <format>
#include <span>
#include <stdexcept>
#include <variant>

#include "code/functions/function_body.hpp"
#include "code/functions/function_table.hpp"
#include "code/functions/function_update.hpp"
#include "code/functions/native_function.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/program_context.hpp"
#include "code/storage/source_map.hpp"
#include "diagnostics/program_error.hpp"
#include "function_batch_verifier.hpp"
#include "verifiers/call_verifier.hpp"
#include "verifiers/eof_verifier.hpp"
#include "verifiers/slot_verifier.hpp"
#include "verifiers/structure_verifier.hpp"

namespace lama::code::detail {

FunctionVerifier::FunctionVerifier(ProgramContext context) : context_(context) {}

void FunctionVerifier::Verify(std::span<const FunctionUpdate> updates) {
  pending_.reserve(updates.size());

  for (const auto& update : updates) CheckUpdate(update);
  for (const auto& update : updates) {
    if (const auto* body = std::get_if<FunctionBody>(&update.target)) CheckInstructions(*body);
  }
}

void FunctionVerifier::CheckInstructions(const FunctionBody& body) const {
  const auto bytes = body.Bytes();
  const auto argument_count = context_.functions.GetArgumentCount(body.Owner());
  try {
    // clang-format off
    VisitInstructions<true>(
        bytes, context_.Operations(), body.Owner(),
        StructureVerifier{body.Owner(), bytes.size(), argument_count},
        EofVerifier{},
        SlotVerifier{context_.allocated_global_count},
        CallVerifier{*this});
    // clang-format on
  } catch (const diagnostics::ProgramError& error) {
    const auto* location = std::get_if<diagnostics::CodeLocation>(&error.Where());
    if (!location) throw;

    const auto offset = location->byte_offset;
    if (const auto source = body.GetSourcePositionBefore(static_cast<std::uint32_t>(offset))) {
      throw diagnostics::ProgramError(error.Reason(), ToDiagnosticLocation(*source));
    }
    throw std::runtime_error(
        std::format("FunctionId {} at body offset {}: {}", body.Owner().value, offset, error.Reason()));
  }
}

void FunctionVerifier::CheckUpdate(const FunctionUpdate& update) {
  const auto argument_count = context_.functions.GetArgumentCount(update.function);
  const auto* body = std::get_if<FunctionBody>(&update.target);
  if (body) {
    if (body->Owner() != update.function) {
      throw std::invalid_argument(std::format("body of FunctionId {} cannot be published for FunctionId {}",
                                              body->Owner().value, update.function.value));
    }
  } else {
    const auto& native = std::get<NativeFunction>(update.target);
    if (native.adapter == nullptr) throw std::invalid_argument("native function requires an adapter");
    if (native.argument_count != argument_count) {
      throw std::invalid_argument(
          std::format("native target for FunctionId {} has the wrong argument count "
                      "(expected {}, got {})",
                      update.function.value, argument_count, native.argument_count));
    }
  }
  if (!pending_.emplace(update.function.value, body).second) {
    throw std::invalid_argument(std::format("duplicate update for FunctionId {}", update.function.value));
  }
}

}  // namespace lama::code::detail

namespace lama::code {

void VerifyFunctionUpdates(ProgramContext context, std::span<const FunctionUpdate> updates) {
  detail::FunctionVerifier(context).Verify(updates);
}

}  // namespace lama::code
