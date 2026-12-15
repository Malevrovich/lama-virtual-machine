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
#include "diagnostics/error.hpp"

namespace lama::execution {

Vm::Vm(VmLimits limits, std::span<char*> arguments, std::span<const code::NativeGlobal> native_globals)
    : functions_(limits.function_capacity),
      code_(operations_, limits.code_capacity),
      literals_(limits.literal_capacity),
      closure_buffer_(limits.closure_buffer_capacity),
      native_globals_(native_globals),
      runtime_(arguments),
      values_(limits.value_stack_capacity, limits.global_capacity, runtime_),
      operands_(values_),
      globals_(values_),
      frames_(limits.activation_stack_capacity, operands_),
      native_scratch_(detail::NativeScratch::Allocate(limits.value_stack_capacity)) {
  code::detail::BindCoreHandlers(operations_);
}

ModuleEntry Vm::CheckModuleEntry(code::FunctionId function, bool require_main_arity) const {
  std::optional<code::CodeIndex> entry;
  try {
    entry = functions_.GetEntry(function);
    const auto& signature = functions_.GetSignature(function);
    if (!signature.AllowsDirectCall()) throw diagnostics::Error("module entry requires a closure");
    const bool has_arguments = require_main_arity || signature.arity != code::Arity::Exact(0);
    const auto argument_count = has_arguments ? 2 : 0;
    if (!signature.arity.Accepts(argument_count)) {
      throw diagnostics::Error("entry function has the wrong argument count (expected {}, got {})",
                               signature.arity.Describe(), argument_count);
    }
    return {*entry, has_arguments};
  } catch (diagnostics::Error& error) {
    AddEntryFrame(error, diagnostics::Stage::kVerification, function, entry);
    throw;
  }
}

[[noreturn]] void Vm::RunModuleImpl(code::FunctionId function, void* context, CompletionHandler on_finished) {
  auto cleanup = std::mem_fn(&Vm::CleanupExecution);
  std::unique_ptr<Vm, decltype(cleanup)> execution(nullptr, cleanup);
  std::optional<code::CodeIndex> entry;
  try {
    if (on_finished_ != nullptr) throw diagnostics::Error("VM is already running");
    const auto module = CheckModuleEntry(function);
    entry = module.ip;
    runtime_.Initialize(values_.LiveRoots());
    execution.reset(this);

    // lamac keeps native main's argc and argv in BEGIN 2. Lama reads the actual arguments
    // from sysargs, so both verified frame slots hold boxed zeros.
    if (module.has_arguments) {
      operands_.Push(BoxInteger(0));
      operands_.Push(BoxInteger(0));
    }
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
  const auto entry = CheckModuleEntry(start_function_).ip;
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
