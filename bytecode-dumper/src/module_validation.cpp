#include "dumper/module.hpp"

#include <type_traits>
#include <unordered_map>
#include <variant>
#include <vector>

#include <boost/pfr/core.hpp>

#include "site.hpp"

namespace lama::dumper {
namespace {

bool IsFunctionEntry(const Instruction& instruction) {
  return instruction.Is<op::Begin>() || instruction.Is<op::BeginClosure>();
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
    auto it = code.begin();
    try {
      while (it != code.end()) {
        if (it->instruction.Is<op::Eof>()) return;

        op::BeginClosure frame;
        if (const auto* begin = it->instruction.TryAs<op::Begin>()) {
          frame = {begin->argument_count, begin->local_count, 0};
        } else if (const auto* closure = it->instruction.TryAs<op::BeginClosure>()) {
          frame = *closure;
        } else {
          throw diagnostics::Error("instruction outside function body");
        }

        const auto begin = it++;
        const auto first = it;
        while (!it->instruction.Is<op::End>()) {
          if (IsFunctionEntry(it->instruction)) throw diagnostics::Error("nested function entry");
          if (it->instruction.Is<op::Eof>()) throw diagnostics::Error("missing END before EOF");
          ++it;
        }
        const FunctionBody body{static_cast<std::size_t>(begin - code.begin()),
                                static_cast<std::size_t>(it - code.begin()), frame};
        const auto end = it;
        for (it = first; it != end; ++it) ValidateInstruction(*it, body);
        ++it;
      }
      throw diagnostics::Error("missing EOF instruction");
    } catch (diagnostics::Error& error) {
      if (it != code.end()) error.RecordSite(InstructionSite(code, it->byte_offset));
      throw;
    }
  }

 private:
  void CheckOperand(std::int32_t, const FunctionBody&) const noexcept {}
  void CheckOperand(std::uint32_t, const FunctionBody&) const noexcept {}

  void CheckOperand(StringRef ref, const FunctionBody&) const {
    if (!module_.strings.Find(ref.byte_offset)) throw diagnostics::Error("invalid string offset {}", ref.byte_offset);
  }

  void CheckOperand(GlobalSlot slot, const FunctionBody&) const {
    if (slot.index >= module_.globals_count) throw diagnostics::Error("global slot out of range");
  }

  void CheckOperand(LocalSlot slot, const FunctionBody& body) const {
    if (slot.index >= body.frame.local_count) throw diagnostics::Error("local slot out of range");
  }

  void CheckOperand(ArgumentSlot slot, const FunctionBody& body) const {
    if (slot.index >= body.frame.argument_count) throw diagnostics::Error("argument slot out of range");
  }

  void CheckOperand(CaptureSlot slot, const FunctionBody& body) const {
    if (slot.index >= body.frame.capture_count) throw diagnostics::Error("capture slot out of range");
  }

  // A direct instruction index is a branch target; function targets use FunctionRef.
  void CheckOperand(InstructionIndex target, const FunctionBody& body) const {
    if (target.index <= body.begin || target.index > body.end) {
      throw diagnostics::Error("jump target outside function body");
    }
  }

  void CheckOperand(const FunctionRef& ref, const FunctionBody& body) const {
    if (const auto* index = std::get_if<InstructionIndex>(&ref)) {
      if (index->index >= static_cast<std::size_t>(module_.code.end() - module_.code.begin())) {
        throw diagnostics::Error("function target index out of range");
      }
    } else {
      CheckOperand(std::get<ExternalSymbol>(ref), body);
    }
  }

  template <typename... Refs>
  void CheckOperand(const std::variant<Refs...>& ref, const FunctionBody& body) const {
    std::visit([&](const auto& value) { CheckOperand(value, body); }, ref);
  }

  template <typename T>
  void CheckOperand(const std::vector<T>& values, const FunctionBody& body) const {
    for (const auto& value : values) CheckOperand(value, body);
  }

  template <typename T>
    requires std::is_aggregate_v<T>
  void CheckOperand(const T& value, const FunctionBody& body) const {
    boost::pfr::for_each_field(value, [&](const auto& field) { CheckOperand(field, body); });
  }

  template <InstructionOperation Op>
  void CheckOperation(const Op&, const FunctionBody&) noexcept {}

  // Operand traversal has already checked function-target bounds and external names.
  void CheckOperation(const op::Call& call, const FunctionBody&) {
    if (const auto* index = std::get_if<InstructionIndex>(&call.target)) {
      if (!module_.code[*index].instruction.Is<op::Begin>()) throw diagnostics::Error("CALL target must be BEGIN");
    }
  }

  void CheckOperation(const op::Closure& closure, const FunctionBody&) {
    const auto* index = std::get_if<InstructionIndex>(&closure.target);
    if (!index) return;

    const auto& target = module_.code[*index].instruction;
    if (!IsFunctionEntry(target)) throw diagnostics::Error("CLOSURE target must be a function entry");
    const auto* begin = target.TryAs<op::BeginClosure>();
    const auto count = closure.captures.size();
    const auto expected =
        begin ? begin->capture_count : inferred_captures_.try_emplace(index->index, count).first->second;
    if (count != expected) throw diagnostics::Error("CLOSURE capture count disagrees with its target");
  }

  void ValidateInstruction(const InstructionSequence::Entry& entry, const FunctionBody& body) {
    entry.instruction.Visit([&](const auto& operation) {
      CheckOperand(operation, body);
      CheckOperation(operation, body);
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
        throw diagnostics::Error("public function {} does not point to a function entry", symbol.name)
            .At({.file = diagnostics::FileLocation{{}, symbol.record}});
      }
    } else if (std::get<GlobalSlot>(symbol.target).index >= module.globals_count) {
      throw diagnostics::Error("public global {} has an invalid index", symbol.name)
          .At({.file = diagnostics::FileLocation{{}, symbol.record}});
    }
  }
}
}  // namespace

void ValidateModule(const Module& module) {
  CodeValidator(module).Validate();
  ValidateExports(module);
}

}  // namespace lama::dumper
