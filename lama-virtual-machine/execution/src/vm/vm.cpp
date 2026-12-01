#include "execution/vm/vm.hpp"

#include <algorithm>
#include <exception>
#include <limits>
#include <stdexcept>
#include <string>

#include "binary_io/bytes.hpp"
#include "code/instruction_encoding.hpp"
#include "execution/operations/core_operations.hpp"

namespace lama::execution {
namespace {

std::size_t ValueWordCount(std::size_t stack_capacity, std::uint32_t global_count) {
  const auto max = std::numeric_limits<std::size_t>::max();
  if (stack_capacity == max || global_count > max - 1 - stack_capacity) {
    throw std::length_error("value storage size overflows");
  }
  return 1 + stack_capacity + global_count;
}

}  // namespace

Vm::Vm(VmLimits limits, std::uint32_t global_count)
    : code_(limits.code_capacity),
      words_(ValueWordCount(limits.value_stack_capacity, global_count), BoxInteger(0)),
      frame_capacity_(limits.activation_stack_capacity),
      origin_{limits.value_stack_capacity + 1},
      sp_(origin_) {
  RegisterCoreOperations(operations_);
  frames_.reserve(frame_capacity_);
}

Value Vm::RunModule(FunctionId function) {
  if (!frames_.empty()) throw std::logic_error("VM is already running");
  const auto entry = functions_.GetEntry(function);
  const auto& body = code_.GetFunctionCode(entry);
  if (frame_capacity_ == 0) throw std::length_error("activation stack exhausted");

  body_end_ = CodeIndex{entry.value + body.byte_size};
  ip_ = entry;
  frames_.push_back({.body_entry_ip = entry, .return_ip = std::nullopt, .base = origin_, .restore_sp = origin_});

  // Error formatting can inspect live frames and values; reset only when leaving RunModule.
  struct ResetOnExit {
    Vm& vm;
    ~ResetOnExit() { vm.ResetExecution(); }
  } reset_on_exit{*this};

  try {
    CheckTermination(body);
    EnterFunction();
    while (!frames_.empty()) {
      const auto operation = TakeOpcode();
      operations_.GetHandlerUnsafe(operation)(*this, operation);
    }
    return result_;
  } catch (const std::exception& error) {
    throw std::runtime_error(DescribeError(function, entry, error.what()));
  }
}

void Vm::EnterFunction() {
  const auto operation = TakeOpcode();
  if (operation != core::kBegin) throw std::runtime_error("function entry must start with BEGIN");
  operations_.GetHandlerUnsafe(operation)(*this, operation);
}

void Vm::CheckTermination(const FunctionCode& body) const {
  const auto end_size = detail::OpcodeSize(core::kEnd);
  if (body.byte_size >= end_size) {
    const CodeIndex end_ip{static_cast<std::uint32_t>(body_end_.value - end_size)};
    try {
      // The final bytes must start an instruction, not be an operand or an EXT suffix.
      code_.GetSourcePosition(end_ip);
      std::size_t cursor = end_ip.value;
      if (detail::ReadOpcode(code_.Bytes().first(body_end_.value), cursor) == core::kEnd && cursor == body_end_.value) {
        return;
      }
    } catch (const std::out_of_range&) {
      // Report a missing END instruction below, including for an invalid instruction boundary.
    }
  }
  throw std::runtime_error("function body must end with a separate END instruction");
}

const Activation& Vm::CurrentFrame() const {
  if (frames_.empty()) throw std::logic_error("VM has no active frame");
  return frames_.back();
}

std::span<const std::byte> Vm::RemainingCode() const {
  const auto& frame = CurrentFrame();
  if (ip_ < frame.body_entry_ip || ip_ > body_end_) throw std::out_of_range("IP is outside the current function body");
  return code_.Bytes().subspan(ip_.value, body_end_.value - ip_.value);
}

std::span<const std::byte> Vm::TakeBytes(std::size_t count) {
  const auto remaining = RemainingCode();
  if (count > remaining.size()) throw std::out_of_range("operand extends past the current function body");
  const auto bytes = remaining.first(count);
  ip_.value += static_cast<std::uint32_t>(count);
  return bytes;
}

OpId Vm::TakeOpcode() {
  const auto code = code_.Bytes();
  return detail::DecodeOpcode([&]() { return std::to_integer<std::uint32_t>(code[ip_.value++]); });
}

std::uint8_t Vm::TakeU8() { return binary_io::ReadNative<std::uint8_t>(TakeBytes(1)); }

std::int8_t Vm::TakeI8() { return binary_io::ReadNative<std::int8_t>(TakeBytes(1)); }

std::int32_t Vm::TakeI32() { return binary_io::ReadNative<std::int32_t>(TakeBytes(4)); }

std::uint32_t Vm::TakeU32() { return binary_io::ReadNative<std::uint32_t>(TakeBytes(4)); }

void Vm::Push(Value value) {
  CurrentFrame();
  if (sp_.value == 1) throw std::length_error("value stack exhausted");
  words_[--sp_.value] = value;
}

Value Vm::Pop() {
  if (sp_ == CurrentFrame().base) throw std::out_of_range("temporary value stack is empty");
  return words_[sp_.value++];
}

void Vm::Begin(std::uint32_t local_count) {
  const auto& frame = CurrentFrame();
  const auto entry_operands_end =
      frame.body_entry_ip.value + detail::OpcodeSize(core::kBegin) + 2 * sizeof(std::uint32_t);
  if (ip_.value != entry_operands_end) throw std::runtime_error("BEGIN is only valid at function entry");
  if (local_count > sp_.value - 1) throw std::length_error("value stack exhausted by local slots");
  const auto base = sp_.value - local_count;
  std::fill(words_.begin() + base, words_.begin() + sp_.value, BoxInteger(0));
  sp_.value = base;
  frames_.back().base = sp_;
}

void Vm::Return() {
  const auto& frame = CurrentFrame();
  if (frame.base.value - sp_.value != 1) throw std::runtime_error("END requires exactly one temporary result");
  result_ = Pop();
  sp_ = frame.restore_sp;
  frames_.pop_back();
}

std::string Vm::DescribeError(FunctionId function, CodeIndex entry, const char* message) const {
  std::optional<SourcePosition> source;
  try {
    source = code_.GetSourcePositionBefore(entry, ip_);
  } catch (const std::out_of_range&) {
    // Keep the function and raw cursor if a source position cannot be recovered.
  }
  std::string location = "FunctionId " + std::to_string(function.value) + " (" + functions_.Get(function).name +
                         "), IP " + std::to_string(ip_.value);
  if (source) {
    location += ", " + source->module + " byte " + std::to_string(source->byte_offset);
    if (source->line) location += " line " + std::to_string(*source->line);
  }
  return location + ": " + message;
}

void Vm::ResetExecution() noexcept {
  frames_.clear();
  sp_ = origin_;
}

}  // namespace lama::execution
