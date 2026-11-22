#include <array>
#include <format>
#include <ostream>
#include <stdexcept>
#include <string_view>

#include "bytecode/bytecode_module.hpp"

namespace lama {
namespace {
using namespace bytecode;

std::string Quoted(std::string_view value) {
  std::string result = "\"";
  for (const unsigned char c : value) {
    switch (c) {
      case '"':
        result += "\\\"";
        break;
      case '\\':
        result += "\\\\";
        break;
      case '\n':
        result += "\\n";
        break;
      case '\r':
        result += "\\r";
        break;
      case '\t':
        result += "\\t";
        break;
      default:
        if (c >= 0x20 && c < 0x7f)
          result += static_cast<char>(c);
        else
          result += std::format("\\x{:02x}", c);
    }
  }
  result += '"';
  return result;
}

std::string FormatString(StringRef ref, const BytecodeModule& module) {
  return Quoted(module.strings.Find(ref.byte_offset).value());
}

std::string CodeAddress(InstructionIndex target, const BytecodeModule& module) {
  if (target.index >= static_cast<std::size_t>(module.code.end() - module.code.begin())) {
    throw std::out_of_range("invalid instruction index in module");
  }
  return std::format("0x{:08x}", module.code[target].byte_offset);
}

std::string FormatFunction(const FunctionRef& ref, const BytecodeModule& module) {
  if (const auto* local = std::get_if<InstructionIndex>(&ref)) return CodeAddress(*local, module);
  return "extern " + FormatString(std::get<ExternalSymbol>(ref).name, module);
}

struct VariablePrinter {
  const BytecodeModule& module;
  std::string operator()(GlobalSlot s) const { return std::format("GLO\t{}", s.index); }
  std::string operator()(LocalSlot s) const { return std::format("LOC\t{}", s.index); }
  std::string operator()(ArgumentSlot s) const { return std::format("ARG\t{}", s.index); }
  std::string operator()(CaptureSlot s) const { return std::format("CLO\t{}", s.index); }
  std::string operator()(ExternalSymbol s) const { return "GLO\textern " + FormatString(s.name, module); }
};

struct InstructionPrinter {
  std::ostream& out;
  const BytecodeModule& module;

  void operator()(const op::Binary& instr) const {
    static constexpr std::array names{"ADD", "SUB", "MUL", "DIV", "MOD", "LT", "LE",
                                      "GT",  "GE",  "EQ",  "NE",  "AND", "OR"};
    out << names.at(static_cast<std::size_t>(instr.kind));
  }

  void operator()(const op::pattern::Pattern& instr) const {
    static constexpr std::array names{"PATT_STR_CMP", "PATT_STRING",  "PATT_ARRAY",  "PATT_SEXP",
                                      "PATT_BOXED",   "PATT_UNBOXED", "PATT_CLOSURE"};
    out << names.at(static_cast<std::size_t>(instr.kind));
  }

  void operator()(op::Sta) const { out << "STA"; }
  void operator()(op::End) const { out << "END"; }
  void operator()(op::Drop) const { out << "DROP"; }
  void operator()(op::Dup) const { out << "DUP"; }
  void operator()(op::Swap) const { out << "SWAP"; }
  void operator()(op::Elem) const { out << "ELEM"; }
  void operator()(op::Eof) const { out << "EOF"; }

  void operator()(const op::Const& instr) const { out << "CONST\t" << instr.value; }

  void operator()(const op::Begin& instr) const {
    out << "BEGIN\t" << instr.argument_count << ' ' << instr.local_count;
  }

  void operator()(const op::BeginClosure& instr) const {
    out << "BEGIN_CLOSURE\t" << instr.argument_count << ' ' << instr.local_count << ' ' << instr.capture_count;
  }

  void operator()(const op::CallClosure& instr) const { out << "CALLC\t" << instr.argument_count; }

  void operator()(const op::Barray& instr) const { out << "BARRAY\t" << instr.length; }

  void operator()(const op::pattern::Array& instr) const { out << "ARRAY\t" << instr.length; }

  void operator()(const op::Line& instr) const { out << "LINE\t" << instr.number; }

  void operator()(const op::Sexp& instr) const {
    out << "SEXP\t" << FormatString(instr.tag, module) << ' ' << instr.field_count;
  }

  void operator()(const op::pattern::Tag& instr) const {
    out << "TAG\t" << FormatString(instr.tag, module) << ' ' << instr.field_count;
  }

  void operator()(const op::StringLiteral& instr) const { out << "STRING\t" << FormatString(instr.value, module); }

  void operator()(const op::Load& instr) const { out << "LD_" << std::visit(VariablePrinter{module}, instr.source); }

  void operator()(const op::Store& instr) const {
    out << "ST_" << std::visit(VariablePrinter{module}, instr.destination);
  }

  void operator()(const op::Jump& instr) const {
    static constexpr std::array names{"JMP", "CJMP_Z", "CJMP_NZ"};
    out << names.at(static_cast<std::size_t>(instr.condition)) << '\t' << CodeAddress(instr.target, module);
  }

  void operator()(const op::Call& instr) const {
    out << "CALL\t" << FormatFunction(instr.target, module) << ' ' << instr.argument_count;
  }

  void operator()(const op::Closure& instr) const {
    out << "CLOSURE\t" << FormatFunction(instr.target, module) << ' ' << instr.captures.size();
    for (const auto& capture : instr.captures) {
      out << ' ' << std::visit(VariablePrinter{module}, capture);
    }
  }

  void operator()(const op::pattern::Fail& instr) const {
    out << (instr.keep_value ? "FAIL_KEEP" : "FAIL") << '\t' << instr.line << ' ' << instr.column;
  }
};
}  // namespace

void bytecode::Instruction::Print(std::ostream& out, const BytecodeModule& module) const {
  std::visit(InstructionPrinter{out, module}, operation_);
}

void BytecodeModule::Dump(std::ostream& out) const {
  const auto& entries = strings.Entries();
  const auto string_bytes = entries.empty() ? 0 : entries.back().byte_offset + entries.back().value.size() + 1;
  out << "Version: " << version << "\nSize of the string table (in bytes): " << string_bytes
      << "\nNumber of global variables: " << globals_count << "\nNumber of imports: " << imports.size()
      << "\nNumber of public symbols: " << public_symbols.size() << "\nCode size: " << code.ByteSize()
      << "\nString table:\n";
  for (const auto& entry : entries) {
    out << std::format("   0x{:08x}: ", entry.byte_offset) << Quoted(entry.value) << '\n';
  }
  out << "Imports:\n";
  for (const auto& name : imports) out << "   " << Quoted(name) << '\n';
  out << "Public functions:\n";
  for (const auto& symbol : public_symbols) {
    if (const auto* target = std::get_if<bytecode::InstructionIndex>(&symbol.target)) {
      out << "   " << CodeAddress(*target, *this) << ": " << Quoted(symbol.name) << '\n';
    }
  }
  out << "Public globals:\n";
  for (const auto& symbol : public_symbols) {
    if (const auto* slot = std::get_if<bytecode::GlobalSlot>(&symbol.target)) {
      out << "   " << slot->index << ": " << Quoted(symbol.name) << '\n';
    }
  }
  out << "Code:\n";
  for (const auto& entry : code) {
    out << std::format("0x{:08x}:\t", entry.byte_offset);
    entry.instruction.Print(out, *this);
    out << '\n';
  }
}
}  // namespace lama
