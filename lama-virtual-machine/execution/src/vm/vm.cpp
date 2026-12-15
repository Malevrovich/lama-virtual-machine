#include "execution/vm/vm.hpp"

#include <exception>
#include <functional>
#include <memory>
#include <new>
#include <optional>
#include <ranges>
#include <utility>

#include "code/functions/function_body.hpp"
#include "code/functions/native_scratch.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/storage/instruction_map.hpp"
#include "code/values/runtime_abi.hpp"
#include "diagnostics/error.hpp"

namespace lama::execution {
namespace {

std::size_t CheckClosureCapacity(std::uint32_t capacity) {
  // Bclosure registers one extra root per capture, excluding the function ID.
  if (capacity > MAX_EXTRA_ROOTS_NUMBER + 1) {
    throw diagnostics::Error("closure buffer exceeds the runtime limit of {} captures", MAX_EXTRA_ROOTS_NUMBER);
  }
  return capacity;
}

}  // namespace

Vm::Vm(VmLimits limits)
    : functions_(limits.function_capacity),
      code_(operations_, limits.code_capacity),
      literals_(limits.literal_capacity),
      closure_buffer_(CheckClosureCapacity(limits.closure_buffer_capacity)),
      values_(limits.value_stack_capacity, limits.global_capacity, runtime_),
      operands_(values_),
      globals_(values_),
      frames_(limits.activation_stack_capacity, operands_),
      native_scratch_(detail::NativeScratch::Allocate(limits.value_stack_capacity)) {
  code::detail::BindCoreHandlers(operations_);
}

code::CodeIndex Vm::CheckModuleEntry(code::FunctionId function, std::optional<std::size_t> argument_count) const {
  std::optional<code::CodeIndex> entry;
  try {
    entry = functions_.GetEntry(function);
    const auto& signature = functions_.GetSignature(function);
    if (!signature.AllowsDirectCall()) throw diagnostics::Error("module entry requires a closure");
    if (argument_count && !signature.arity.Accepts(*argument_count)) {
      throw diagnostics::Error("entry function has the wrong argument count (expected {}, got {})",
                               signature.arity.Describe(), *argument_count);
    }
    return *entry;
  } catch (diagnostics::Error& error) {
    AddEntryFrame(error, diagnostics::Stage::kVerification, function, entry);
    throw;
  }
}

[[noreturn]] void Vm::RunModuleImpl(code::FunctionId function, std::span<const Value> arguments, void* context,
                                    CompletionHandler on_finished) {
  auto cleanup = std::mem_fn(&Vm::CleanupExecution);
  std::unique_ptr<Vm, decltype(cleanup)> execution(nullptr, cleanup);
  std::optional<code::CodeIndex> entry;
  try {
    if (on_finished_ != nullptr) throw diagnostics::Error("VM is already running");
    entry = CheckModuleEntry(function, arguments.size());
    values_.InitializeRuntime();
    execution.reset(this);

    operands_.PushArguments(arguments);
    frames_.EnterRoot(*entry, code::CodeStore::kEofEntry);
  } catch (diagnostics::Error& error) {
    AddEntryFrame(error, diagnostics::Stage::kExecution, function, entry);
    throw;
  }

  ip_ = *entry;
  start_function_ = function;
  completion_context_ = context;
  on_finished_ = on_finished;

  try {
    for (;;) {
      const auto operation = TakeOpcode();
      operations_.GetHandler(operation)(*this, operation);
    }
  } catch (diagnostics::Error& error) {
    AddExecutionFrames(error);
    throw;
  } catch (const std::bad_alloc&) {
    throw;
  } catch (const std::exception& error) {
    ReportInternal(error.what());
  } catch (...) {
    ReportInternal("unknown exception");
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
  const auto entry = CheckModuleEntry(start_function_, std::nullopt);
  frames_.EnterRoot(entry, code::CodeStore::kEofEntry);
  ip_ = entry;
}

code::OpId Vm::TakeOpcode() noexcept { return code::detail::DecodeOpcode(code_.Bytes(), ip_.value); }

const code::SourcePosition* Vm::CurrentSource() const noexcept {
  if (frames_.Empty()) return nullptr;
  const auto* body = code_.FindFunctionCode(frames_.Current().body_entry_ip);
  const auto* position = body ? body->GetExecutingInstruction(ip_) : nullptr;
  return position && position->source ? &*position->source : nullptr;
}

void Vm::AddEntryFrame(diagnostics::Error& error, diagnostics::Stage stage, code::FunctionId function,
                       std::optional<code::CodeIndex> entry) const {
  diagnostics::Location at;
  if (entry) {
    at.executable = code::FunctionBody::kEntryOffset;
    at.source = code_.GetFunctionCode(*entry).Positions().SourceAt(*at.executable);
  }
  at.function = functions_.Describe(function, at.source);
  error.AddFrame(stage, std::move(at));
}

void Vm::AddExecutionFrames(diagnostics::Error& error) const {
  auto cursor = ip_;
  auto stage = diagnostics::Stage::kExecution;
  for (const auto& frame : frames_.Frames() | std::views::reverse) {
    error.AddFrame<code::BodyOffset>(stage, [&](auto offset) {
      diagnostics::Location at{.executable = offset};
      const auto* body = code_.FindFunctionCode(frame.body_entry_ip);
      if (!body) return at;
      at.function = functions_.Describe(body->Owner(), body->Positions().SourceAt(code::FunctionBody::kEntryOffset));
      const auto* position = offset ? body->Positions().Find(*offset) : body->GetExecutingInstruction(cursor);
      if (position) {
        at.executable = position->start;
        at.source = position->source;
      }
      return at;
    });
    stage = diagnostics::Stage::kCaller;
    cursor = frame.return_ip;
  }
}

void Vm::ReportInternal(const char* reason) const {
  if (frames_.Empty()) throw;  // EOF invokes the host callback after the root has returned.
  diagnostics::Error error("{}", reason);
  error.AddFrame(diagnostics::Stage::kInternal);
  AddExecutionFrames(error);
  throw error;
}

}  // namespace lama::execution
