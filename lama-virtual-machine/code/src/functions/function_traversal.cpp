#include "code/functions/function_traversal.hpp"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <variant>

#include "code/storage/code_store.hpp"
#include "code/functions/function_table.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/operations/core/control_flow.hpp"
#include "code/operations/operation_registry.hpp"
#include "verification/function_diagnostics.hpp"

namespace lama::code {

std::vector<FunctionId> WalkReachableFunctions(const CodeStore& code, const FunctionTable& functions, FunctionId start,
                                               std::span<std::uint8_t> visited,
                                               const std::function<void(const FunctionCode&)>& visit) {
  if (visited.size() < functions.Size()) throw std::invalid_argument("traversal marks do not cover the function table");
  if (std::holds_alternative<BytecodeFunction>(functions.Get(start).target)) functions.GetEntry(start);
  if (visited[start.value]) return {};
  std::vector<FunctionId> reached;
  reached.reserve(functions.Size());
  reached.push_back(start);
  visited[start.value] = 1;
  try {
    for (std::size_t index = 0; index < reached.size(); ++index) {
      if (std::holds_alternative<NativeFunction>(functions.GetUnsafe(reached[index]).target)) continue;
      const auto body_entry = functions.GetEntryUnsafe(reached[index]);
      const auto& function = code.GetFunctionCode(body_entry);

      const auto body = code.Bytes().subspan(body_entry.value, function.byte_size);
      std::size_t cursor = 0;
      while (cursor < body.size()) {
        const auto operation = detail::DecodeOpcode(body, cursor);
        const auto operands_begin = cursor;
        for (const auto kind : code.Operations().GetDescription(operation).operands)
          cursor += detail::OperandSize(kind);
        if (operation != core::Call::id) continue;

        const FunctionId target{detail::ReadU32(body, operands_begin)};
        try {
          if (std::holds_alternative<BytecodeFunction>(functions.Get(target).target)) functions.GetEntry(target);
        } catch (const std::logic_error& error) {
          detail::FailFunctionAt(code, function, cursor, error.what());
        }
        if (visited[target.value]) continue;
        reached.push_back(target);
        visited[target.value] = 1;
      }
      visit(function);
    }
  } catch (...) {
    for (const auto function : reached) visited[function.value] = 0;
    throw;
  }
  return reached;
}

}  // namespace lama::code
