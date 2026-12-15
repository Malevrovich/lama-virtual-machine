#include "verification/function_publication.hpp"

#include <cstddef>
#include <span>
#include <variant>
#include <vector>

#include "code/functions/function_body.hpp"
#include "code/functions/function_table.hpp"
#include "code/functions/function_update.hpp"
#include "code/functions/native_function.hpp"
#include "code/program_context.hpp"
#include "code/storage/code_store.hpp"
#include "diagnostics/error.hpp"
#include "verification/function_verifier.hpp"

namespace lama::code {

void PublishFunctions(ProgramContext context, std::span<const FunctionUpdate> updates) {
  try {
    VerifyFunctionUpdates(context, updates);
  } catch (diagnostics::Error& error) {
    error.AddFrame(diagnostics::Stage::kPublication);
    throw;
  }

  std::vector<FunctionEntry::Target> targets;
  targets.reserve(updates.size());
  for (const auto& update : updates) {
    const auto& target = update.target;
    if (const auto* body = std::get_if<FunctionBody>(&target)) {
      try {
        targets.emplace_back(BytecodeFunction{context.code.Append(*body)});
      } catch (diagnostics::Error& error) {
        const auto entry = body->Positions().SourceAt(FunctionBody::kEntryOffset);
        error.AddFrame(diagnostics::Stage::kPublication,
                       {.function = context.functions.Describe(update.function, entry)});
        throw;
      }
    } else {
      targets.emplace_back(std::get<NativeFunction>(target).adapter);
    }
  }

  for (std::size_t i = 0; i < updates.size(); ++i) {
    context.functions.Publish(updates[i].function, targets[i]);
  }
}

}  // namespace lama::code
