#include "dumper/module.hpp"

#include <format>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <variant>
#include <vector>

#include <boost/pfr/core.hpp>

namespace lama::dumper {
namespace {

bool IsFunctionEntry(const Instruction& instruction) {
  return instruction.Is<op::Begin>() || instruction.Is<op::BeginClosure>();
}

[[noreturn]] void FailAt(std::size_t offset, std::string_view reason) {
  throw std::runtime_error(std::format("code at 0x{:08x}: {}", offset, reason));
}

struct FunctionBody {
  std::size_t begin;
  std::size_t end;
  op::BeginClosure frame;
};

class CodeValidator {
 public:
  explicit CodeValidator(const Module& module) : module_(module) {}

  void Validate() {
    const auto& code = module_.code;
    for (auto it = code.begin(); it != code.end();) {
      if (it->instruction.Is<op::Eof>()) return;

      op::BeginClosure frame;
      if (const auto* begin = it->instruction.TryAs<op::Begin>()) {
        frame = {begin->argument_count, begin->local_count, 0};
      } else if (const auto* closure = it->instruction.TryAs<op::BeginClosure>()) {
        frame = *closure;
      } else {
        FailAt(it->byte_offset, "instruction outside function body");
      }

      const auto begin = it++;
      const auto first = it;
      while (!it->instruction.Is<op::End>()) {
        if (IsFunctionEntry(it->instruction)) FailAt(it->byte_offset, "nested function entry");
        if (it->instruction.Is<op::Eof>()) FailAt(it->byte_offset, "missing END before EOF");
        ++it;
      }
      const FunctionBody body{static_cast<std::size_t>(begin - code.begin()),
                              static_cast<std::size_t>(it - code.begin()), frame};
      for (auto instruction = first; instruction != it; ++instruction) ValidateInstruction(*instruction, body);
      ++it;
    }
    throw std::runtime_error("missing EOF instruction");
  }

 private:
  void CheckOperand(std::int32_t, const FunctionBody&, std::size_t) const noexcept {}
  void CheckOperand(std::uint32_t, const FunctionBody&, std::size_t) const noexcept {}

  void CheckOperand(StringRef ref, const FunctionBody&, std::size_t offset) const {
    if (!module_.strings.Find(ref.byte_offset))
      FailAt(offset, std::format("invalid string offset {}", ref.byte_offset));
  }

  void CheckOperand(GlobalSlot slot, const FunctionBody&, std::size_t offset) const {
    if (slot.index >= module_.globals_count) FailAt(offset, "global slot out of range");
  }

  void CheckOperand(LocalSlot slot, const FunctionBody& body, std::size_t offset) const {
    if (slot.index >= body.frame.local_count) FailAt(offset, "local slot out of range");
  }

  void CheckOperand(ArgumentSlot slot, const FunctionBody& body, std::size_t offset) const {
    if (slot.index >= body.frame.argument_count) FailAt(offset, "argument slot out of range");
  }

  void CheckOperand(CaptureSlot slot, const FunctionBody& body, std::size_t offset) const {
    if (slot.index >= body.frame.capture_count) FailAt(offset, "capture slot out of range");
  }

  // A direct instruction index is a branch target; function targets use FunctionRef.
  void CheckOperand(InstructionIndex target, const FunctionBody& body, std::size_t offset) const {
    if (target.index <= body.begin || target.index > body.end) {
      FailAt(offset, "jump target outside function body");
    }
  }

  void CheckOperand(const FunctionRef& ref, const FunctionBody& body, std::size_t offset) const {
    if (const auto* index = std::get_if<InstructionIndex>(&ref)) {
      if (index->index >= static_cast<std::size_t>(module_.code.end() - module_.code.begin())) {
        FailAt(offset, "function target index out of range");
      }
    } else {
      CheckOperand(std::get<ExternalSymbol>(ref), body, offset);
    }
  }

  template <typename... Refs>
  void CheckOperand(const std::variant<Refs...>& ref, const FunctionBody& body, std::size_t offset) const {
    std::visit([&](const auto& value) { CheckOperand(value, body, offset); }, ref);
  }

  template <typename T>
  void CheckOperand(const std::vector<T>& values, const FunctionBody& body, std::size_t offset) const {
    for (const auto& value : values) CheckOperand(value, body, offset);
  }

  template <typename T>
    requires std::is_aggregate_v<T>
  void CheckOperand(const T& value, const FunctionBody& body, std::size_t offset) const {
    boost::pfr::for_each_field(value, [&](const auto& field) { CheckOperand(field, body, offset); });
  }

  template <InstructionOperation Op>
  void CheckOperation(const Op&, const FunctionBody&, std::size_t) noexcept {}

  // Operand traversal has already checked function-target bounds and external names.
  void CheckOperation(const op::Call& call, const FunctionBody&, std::size_t offset) {
    if (const auto* index = std::get_if<InstructionIndex>(&call.target)) {
      if (!module_.code[*index].instruction.Is<op::Begin>()) FailAt(offset, "CALL target must be BEGIN");
    }
  }

  void CheckOperation(const op::Closure& closure, const FunctionBody&, std::size_t offset) {
    const auto* index = std::get_if<InstructionIndex>(&closure.target);
    if (!index) return;

    const auto& target = module_.code[*index].instruction;
    if (!IsFunctionEntry(target)) FailAt(offset, "CLOSURE target must be a function entry");
    const auto* begin = target.TryAs<op::BeginClosure>();
    const auto count = closure.captures.size();
    const auto expected =
        begin ? begin->capture_count : inferred_captures_.try_emplace(index->index, count).first->second;
    if (count != expected) FailAt(offset, "CLOSURE capture count disagrees with its target");
  }

  void ValidateInstruction(const InstructionSequence::Entry& entry, const FunctionBody& body) {
    entry.instruction.Visit([&](const auto& operation) {
      CheckOperand(operation, body, entry.byte_offset);
      CheckOperation(operation, body, entry.byte_offset);
    });
  }

  const Module& module_;
  std::unordered_map<std::size_t, std::size_t> inferred_captures_;
};

void ValidateExports(const Module& module) {
  const auto size = static_cast<std::size_t>(module.code.end() - module.code.begin());
  for (const auto& symbol : module.public_symbols) {
    if (const auto* index = std::get_if<InstructionIndex>(&symbol.target)) {
      if (index->index >= size || !IsFunctionEntry(module.code[*index].instruction)) {
        throw std::runtime_error(std::format("public function {} does not point to a function entry", symbol.name));
      }
    } else if (std::get<GlobalSlot>(symbol.target).index >= module.globals_count) {
      throw std::runtime_error(std::format("public global {} has an invalid index", symbol.name));
    }
  }
}
}  // namespace

void ValidateModule(const Module& module) {
  CodeValidator(module).Validate();
  ValidateExports(module);
}

}  // namespace lama::dumper
