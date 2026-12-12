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
#include "verification/function_verifier.hpp"

namespace lama::code {

void PublishFunctions(ProgramContext context, std::span<const FunctionUpdate> updates) {
  VerifyFunctionUpdates(context, updates);
  std::vector<FunctionEntry::Target> targets;
  targets.reserve(updates.size());
  for (const auto& update : updates) {
    const auto& target = update.target;
    if (const auto* body = std::get_if<FunctionBody>(&target)) {
      targets.emplace_back(BytecodeFunction{context.code.Append(*body)});
    } else {
      targets.emplace_back(std::get<NativeFunction>(target));
    }
  }

  for (std::size_t i = 0; i < updates.size(); ++i) {
    context.functions.Publish(updates[i].function, targets[i]);
  }
}

}  // namespace lama::code
