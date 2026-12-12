#include "dumper/module.hpp"

#include <format>
#include <ostream>
#include <string_view>
#include <type_traits>
#include <variant>

#include <boost/pfr/core.hpp>

#include "diagnostics/error.hpp"

namespace lama::dumper {
namespace {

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

std::string FormatString(StringRef ref, const Module& module) {
  return Quoted(module.strings.Find(ref.byte_offset).value());
}

std::string CodeAddress(InstructionIndex target, const Module& module) {
  if (target.index >= static_cast<std::size_t>(module.code.end() - module.code.begin())) {
    throw diagnostics::Error("invalid instruction index in module");
  }
  return std::format("0x{:08x}", module.code[target].byte_offset);
}

struct CapturePrinter {
  const Module& module;
  std::string operator()(GlobalSlot s) const { return std::format("GLO\t{}", s.index); }
  std::string operator()(LocalSlot s) const { return std::format("LOC\t{}", s.index); }
  std::string operator()(ArgumentSlot s) const { return std::format("ARG\t{}", s.index); }
  std::string operator()(CaptureSlot s) const { return std::format("CLO\t{}", s.index); }
  std::string operator()(ExternalSymbol s) const { return "GLO\textern " + FormatString(s.name, module); }
};

struct OperandPrinter {
  std::ostream& out;
  const Module& module;

  void operator()(std::int32_t value) const { out << value; }
  void operator()(std::uint32_t value) const { out << value; }
  void operator()(StringRef ref) const { out << FormatString(ref, module); }
  void operator()(InstructionIndex index) const { out << CodeAddress(index, module); }
  void operator()(ExternalSymbol ref) const { out << "extern " << FormatString(ref.name, module); }

  template <typename... Refs>
  void operator()(const std::variant<Refs...>& ref) const {
    std::visit(*this, ref);
  }

  void operator()(const CaptureList& captures) const {
    out << captures.size();
    for (const auto& capture : captures) {
      out << ' ' << std::visit(CapturePrinter{module}, capture);
    }
  }

  template <typename T>
    requires std::is_aggregate_v<T>
  void operator()(const T& value) const {
    PrintFields(value, "");
  }

  template <typename T>
  void PrintFields(const T& value, std::string_view first_separator) const {
    auto separator = first_separator;
    boost::pfr::for_each_field(value, [&](const auto& field) {
      out << separator;
      (*this)(field);
      separator = " ";
    });
  }
};
}  // namespace

void Instruction::Print(std::ostream& out, const Module& module) const {
  Visit([&](const auto& operation) {
    out << operation.mnemonic;
    OperandPrinter{out, module}.PrintFields(operation, "\t");
  });
}

void Module::Dump(std::ostream& out) const {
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
  for (const auto& import : imports) out << "   " << Quoted(import.name) << '\n';
  out << "Public functions:\n";
  for (const auto& symbol : public_symbols) {
    if (const auto* target = std::get_if<InstructionIndex>(&symbol.target)) {
      out << "   " << CodeAddress(*target, *this) << ": " << Quoted(symbol.name) << '\n';
    }
  }
  out << "Public globals:\n";
  for (const auto& symbol : public_symbols) {
    if (const auto* slot = std::get_if<GlobalSlot>(&symbol.target)) {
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
}  // namespace lama::dumper
