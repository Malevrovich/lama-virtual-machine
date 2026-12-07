#include "execution/vm/vm.hpp"

#include <exception>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>

#include "code/code/impl/instruction_encoding.hpp"

namespace lama::execution {
Vm::Vm(VmLimits limits, std::uint32_t global_capacity)
    : functions_(limits.function_capacity),
      code_(operations_, limits.code_capacity),
      values_(limits.value_stack_capacity, global_capacity, runtime_),
      operands_(values_),
      globals_(values_),
      frames_(limits.activation_stack_capacity, operands_) {
  detail::BindCoreHandlers(operations_);
}

[[noreturn]] void Vm::RunModuleImpl(FunctionId function, std::span<const Value> arguments, void* context,
                                    CompletionHandler on_finished) {
  if (on_finished_ != nullptr) throw std::logic_error("VM is already running");
  const auto entry = functions_.GetEntry(function);
  const auto expected = code_.GetFunctionCode(entry).argument_count;
  if (expected != arguments.size()) {
    throw std::invalid_argument("entry FunctionId " + std::to_string(function.value) + " expects " +
                                std::to_string(expected) + " arguments, got " + std::to_string(arguments.size()));
  }
  functions_.VerifyCalls(function, code_);
  values_.InitializeRuntime();

  auto cleanup = std::mem_fn(&Vm::CleanupExecution);
  const std::unique_ptr<Vm, decltype(cleanup)> execution(this, cleanup);

  operands_.PushArguments(arguments);
  frames_.EnterRoot(entry, CodeStore::kEofEntry);
  ip_ = entry;
  start_function_ = function;
  completion_context_ = context;
  on_finished_ = on_finished;

  try {
    for (;;) {
      const auto operation = TakeOpcode();
      operations_.GetHandler(operation)(*this, operation);
    }
  } catch (const std::exception& error) {
    if (frames_.Empty()) throw;  // EOF belongs to the host, not a bytecode activation.
    throw std::runtime_error(DescribeError(error.what()));
  } catch (...) {
    if (frames_.Empty()) throw;
    throw std::runtime_error(DescribeError("unknown exception"));
  }
}

void Vm::CleanupExecution() noexcept {
  frames_.Reset();
  PublishRoots();
  on_finished_ = nullptr;
  completion_context_ = nullptr;
}

void Vm::FinishModule() {
  PublishRoots();
  on_finished_(completion_context_, values_.Values()[operands_.Pointer().value]);
  operands_.Pop(operands_.Origin());
  const auto entry = functions_.GetEntry(start_function_);
  frames_.EnterRoot(entry, CodeStore::kEofEntry);
  ip_ = entry;
}

OpId Vm::TakeOpcode() noexcept { return detail::DecodeOpcode(code_.Bytes(), ip_.value); }

std::string Vm::DescribeError(const char* message) const {
  const auto entry = frames_.Current().body_entry_ip;
  const auto function = code_.GetFunctionCode(entry).owner;
  std::optional<SourcePosition> source;
  try {
    source = code_.GetSourcePositionBefore(entry, ip_);
  } catch (const std::out_of_range&) {
  }
  std::string location = "FunctionId " + std::to_string(function.value) + ", IP " + std::to_string(ip_.value);
  if (source) {
    location += ", " + source->module + " byte " + std::to_string(source->byte_offset);
    if (source->line) location += " line " + std::to_string(*source->line);
  }
  return location + ": " + message;
}

}  // namespace lama::execution
