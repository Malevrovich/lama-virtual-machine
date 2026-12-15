#include "verification/function_publication.hpp"

#include <span>
#include <utility>
#include <variant>

#include "code/functions/function_body.hpp"
#include "code/functions/function_table.hpp"
#include "code/functions/function_update.hpp"
#include "code/functions/native_function.hpp"
#include "code/program_context.hpp"
#include "code/storage/code_store.hpp"
#include "diagnostics/error.hpp"
#include "verification/function_verifier.hpp"

namespace lama::code {
namespace {

void CheckPlacement(ProgramContext context, std::span<const FunctionUpdate> updates) {
  const auto& code = context.code;
  auto bytes = code.Capacity() - code.Size();
  auto versions = code.VersionCapacity() - code.VersionCount();
  for (const auto& update : updates) {
    const auto* body = std::get_if<FunctionBody>(&update.target);
    if (!body) continue;

    const auto size = body->Bytes().size();
    if (size > bytes || versions == 0) {
      diagnostics::Error error("{}", size > bytes ? "code store exhausted" : "code version limit exceeded");
      const auto entry = body->Positions().SourceAt(FunctionBody::kEntryOffset);
      error.AddFrame(diagnostics::Stage::kPublication,
                     {.function = context.functions.Describe(update.function, entry)});
      throw error;
    }
    bytes -= size;
    --versions;
  }
}

}  // namespace

void PublishFunctions(ProgramContext context, std::span<FunctionUpdate> updates) {
  try {
    VerifyFunctionUpdates(context, updates);
  } catch (diagnostics::Error& error) {
    error.AddFrame(diagnostics::Stage::kPublication);
    throw;
  }

  // A verified CALL may depend on a later update. Placement must not fail after installing its caller.
  CheckPlacement(context, updates);
  for (auto& update : updates) {
    if (auto* body = std::get_if<FunctionBody>(&update.target)) {
      context.functions.Publish(update.function, BytecodeFunction{context.code.Append(std::move(*body))});
    } else {
      context.functions.Publish(update.function, std::get<NativeFunction>(update.target).adapter);
    }
  }
}

}  // namespace lama::code
