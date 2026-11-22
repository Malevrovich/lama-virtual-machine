#include <format>
#include <stdexcept>
#include <string_view>
#include <unordered_map>

#include "bytecode/bytecode_module.hpp"

namespace lama {
namespace {
using namespace bytecode;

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
  explicit CodeValidator(const BytecodeModule& module) : module_(module) {}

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
  void CheckString(StringRef ref, std::size_t offset) const {
    if (!module_.strings.Find(ref.byte_offset))
      FailAt(offset, std::format("invalid string offset {}", ref.byte_offset));
  }

  void CheckVariable(const VariableRef& ref, const op::BeginClosure& frame, std::size_t offset) const {
    if (const auto* external = std::get_if<ExternalSymbol>(&ref)) {
      CheckString(external->name, offset);
    } else if (const auto* global = std::get_if<GlobalSlot>(&ref)) {
      if (global->index >= module_.globals_count) FailAt(offset, "global slot out of range");
    } else if (const auto* local = std::get_if<LocalSlot>(&ref)) {
      if (local->index >= frame.local_count) FailAt(offset, "local slot out of range");
    } else if (const auto* arg = std::get_if<ArgumentSlot>(&ref)) {
      if (arg->index >= frame.argument_count) FailAt(offset, "argument slot out of range");
    } else if (std::get<CaptureSlot>(ref).index >= frame.capture_count) {
      FailAt(offset, "capture slot out of range");
    }
  }

  const Instruction& Target(InstructionIndex index, std::size_t offset) const {
    if (index.index >= static_cast<std::size_t>(module_.code.end() - module_.code.begin())) {
      FailAt(offset, "function target index out of range");
    }
    return module_.code[index].instruction;
  }

  void CheckClosure(const op::Closure& closure, const FunctionBody& body, std::size_t offset) {
    for (const auto& ref : closure.captures) CheckVariable(ref, body.frame, offset);
    if (const auto* external = std::get_if<ExternalSymbol>(&closure.target)) {
      CheckString(external->name, offset);
      return;
    }
    const auto index = std::get<InstructionIndex>(closure.target);
    const auto& target = Target(index, offset);
    if (!IsFunctionEntry(target)) FailAt(offset, "CLOSURE target must be a function entry");
    const auto* begin = target.TryAs<op::BeginClosure>();
    const auto count = closure.captures.size();
    const auto expected =
        begin ? begin->capture_count : inferred_captures_.try_emplace(index.index, count).first->second;
    if (count != expected) FailAt(offset, "CLOSURE capture count disagrees with its target");
  }

  void ValidateInstruction(const InstructionSequence::Entry& entry, const FunctionBody& body) {
    const auto& instruction = entry.instruction;
    const auto offset = entry.byte_offset;
    if (const auto* jump = instruction.TryAs<op::Jump>()) {
      if (jump->target.index <= body.begin || jump->target.index > body.end) {
        FailAt(offset, "jump target outside function body");
      }
    } else if (const auto* call = instruction.TryAs<op::Call>()) {
      if (const auto* index = std::get_if<InstructionIndex>(&call->target)) {
        if (!Target(*index, offset).Is<op::Begin>()) FailAt(offset, "CALL target must be BEGIN");
      } else {
        CheckString(std::get<ExternalSymbol>(call->target).name, offset);
      }
    } else if (const auto* closure = instruction.TryAs<op::Closure>()) {
      CheckClosure(*closure, body, offset);
    } else if (const auto* load = instruction.TryAs<op::Load>()) {
      CheckVariable(load->source, body.frame, offset);
    } else if (const auto* store = instruction.TryAs<op::Store>()) {
      CheckVariable(store->destination, body.frame, offset);
    } else if (const auto* literal = instruction.TryAs<op::StringLiteral>()) {
      CheckString(literal->value, offset);
    } else if (const auto* sexp = instruction.TryAs<op::Sexp>()) {
      CheckString(sexp->tag, offset);
    } else if (const auto* tag = instruction.TryAs<op::pattern::Tag>()) {
      CheckString(tag->tag, offset);
    }
  }

  const BytecodeModule& module_;
  std::unordered_map<std::size_t, std::size_t> inferred_captures_;
};

void ValidateExports(const BytecodeModule& module) {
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

void ValidateBytecodeModule(const BytecodeModule& module) {
  CodeValidator(module).Validate();
  ValidateExports(module);
}

}  // namespace lama
