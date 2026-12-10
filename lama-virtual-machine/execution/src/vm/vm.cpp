#include "execution/vm/vm.hpp"

#include <exception>
#include <format>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>

#include "diagnostics/program_error.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/storage/source_map.hpp"

namespace lama::execution {
Vm::Vm(VmLimits limits, std::uint32_t global_capacity)
    : functions_(limits.function_capacity),
      code_(operations_, limits.code_capacity),
      values_(limits.value_stack_capacity, global_capacity, runtime_),
      operands_(values_),
      globals_(values_),
      frames_(limits.activation_stack_capacity, operands_) {
  code::detail::BindCoreHandlers(operations_);
}

code::CodeIndex Vm::VerifyModuleEntry(code::FunctionId function, std::size_t argument_count) {
  const auto entry = functions_.GetEntry(function);
  const auto expected = code_.GetFunctionCode(entry).argument_count;
  if (expected != argument_count) {
    if (const auto source = code_.GetSourcePositionBefore(entry, entry)) {
      throw diagnostics::ProgramError(
          std::format("entry function has the wrong argument count (expected {}, got {})", expected, argument_count),
          ToDiagnosticLocation(*source));
    }
    throw std::invalid_argument("entry FunctionId " + std::to_string(function.value) + " expects " +
                                std::to_string(expected) + " arguments, got " + std::to_string(argument_count));
  }
  functions_.VerifyCalls(function, code_);
  return entry;
}

[[noreturn]] void Vm::RunModuleImpl(code::FunctionId function, std::span<const Value> arguments, void* context,
                                    CompletionHandler on_finished) {
  if (on_finished_ != nullptr) throw std::logic_error("VM is already running");
  const auto entry = VerifyModuleEntry(function, arguments.size());
  values_.InitializeRuntime();

  auto cleanup = std::mem_fn(&Vm::CleanupExecution);
  const std::unique_ptr<Vm, decltype(cleanup)> execution(this, cleanup);

  operands_.PushArguments(arguments);
  frames_.EnterRoot(entry, code::CodeStore::kEofEntry);
  ip_ = entry;
  start_function_ = function;
  completion_context_ = context;
  on_finished_ = on_finished;

  try {
    for (;;) {
      const auto operation = TakeOpcode();
      operations_.GetHandler(operation)(*this, operation);
    }
  } catch (const diagnostics::ProgramError& error) {
    if (!frames_.Empty() && std::holds_alternative<std::monostate>(error.Where())) {
      if (const auto source = CurrentSourcePosition()) {
        throw diagnostics::ProgramError(error.Reason(), ToDiagnosticLocation(*source));
      }
      throw diagnostics::ProgramError(DescribeFunctionError(error.Reason().c_str()));
    }
    throw;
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
  frames_.EnterRoot(entry, code::CodeStore::kEofEntry);
  ip_ = entry;
}

code::OpId Vm::TakeOpcode() noexcept { return code::detail::DecodeOpcode(code_.Bytes(), ip_.value); }

std::optional<code::SourcePosition> Vm::CurrentSourcePosition() const {
  try {
    return code_.GetSourcePositionBefore(frames_.Current().body_entry_ip, ip_);
  } catch (const std::out_of_range&) {
    return std::nullopt;
  }
}

std::string Vm::DescribeError(const char* message) const {
  if (const auto source = CurrentSourcePosition()) {
    return diagnostics::FormatError(message, ToDiagnosticLocation(*source));
  }
  return DescribeFunctionError(message);
}

std::string Vm::DescribeFunctionError(const char* message) const {
  const auto function = code_.GetFunctionCode(frames_.Current().body_entry_ip).owner;
  return std::format("FunctionId {}, IP {}: {}", function.value, ip_.value, message);
}

}  // namespace lama::execution
