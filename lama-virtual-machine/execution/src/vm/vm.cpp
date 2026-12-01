#include "execution/vm/vm.hpp"

#include <algorithm>
#include <exception>
#include <limits>
#include <stdexcept>
#include <string>

#include "binary_io/bytes.hpp"
#include "code/instruction_encoding.hpp"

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
    : code_(operations_, limits.code_capacity),
      words_(ValueWordCount(limits.value_stack_capacity, global_count), BoxInteger(0)),
      frame_capacity_(limits.activation_stack_capacity),
      origin_{limits.value_stack_capacity + 1},
      sp_(origin_) {
  frames_.reserve(frame_capacity_);
}

Value Vm::RunModule(FunctionId function) {
  if (!frames_.empty()) throw std::logic_error("VM is already running");
  const auto entry = functions_.GetEntry(function);
  if (frame_capacity_ == 0) throw std::length_error("activation stack exhausted");

  ip_ = entry;
  frames_.push_back({.body_entry_ip = entry, .return_ip = std::nullopt, .base = origin_, .restore_sp = origin_});

  try {
    while (!frames_.empty()) {
      const auto operation = TakeOpcode();
      operations_.GetHandlerUnsafe(operation)(*this, operation);
    }
    return result_;
  } catch (const std::exception& error) {
    const auto message = DescribeError(function, entry, error.what());
    ResetExecution();
    throw std::runtime_error(message);
  } catch (...) {
    const auto message = DescribeError(function, entry, "unknown exception");
    ResetExecution();
    throw std::runtime_error(message);
  }
}

template <typename T>
T Vm::TakeNative() {
  const auto value = binary_io::ReadNativeUnsafe<T>(code_.Bytes().data() + ip_.value);
  ip_.value += sizeof(T);
  return value;
}

OpId Vm::TakeOpcode() {
  const auto code = code_.Bytes();
  return detail::DecodeOpcode([&]() { return std::to_integer<std::uint32_t>(code[ip_.value++]); });
}

std::uint8_t Vm::TakeU8() { return TakeNative<std::uint8_t>(); }

std::int8_t Vm::TakeI8() { return TakeNative<std::int8_t>(); }

std::int32_t Vm::TakeI32() { return TakeNative<std::int32_t>(); }

std::uint32_t Vm::TakeU32() { return TakeNative<std::uint32_t>(); }

void Vm::Push(Value value) {
  if (sp_.value == 1) throw std::length_error("value stack exhausted");
  words_[--sp_.value] = value;
}

Value Vm::Pop() {
  if (sp_ == frames_.back().base) throw std::out_of_range("temporary value stack is empty");
  return words_[sp_.value++];
}

void Vm::Begin(std::uint32_t local_count) {
  if (local_count > sp_.value - 1) throw std::length_error("value stack exhausted by local slots");
  const auto base = sp_.value - local_count;
  std::fill(words_.begin() + base, words_.begin() + sp_.value, BoxInteger(0));
  sp_.value = base;
  frames_.back().base = sp_;
}

void Vm::Return() {
  const auto& frame = frames_.back();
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
