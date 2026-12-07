#include "module_translator.hpp"

#include <format>
#include <utility>
#include <variant>

#include "diagnostics.hpp"
#include "distribution_bytecode/instruction_decoder.hpp"

namespace lama::bytecode_translator::detail {

ModuleTranslator::ModuleTranslator(execution::CodeStore& code, execution::FunctionTable& function_table,
                                   CallLinker& linker, std::string_view name, std::size_t module_index,
                                   std::vector<PreparedFunction>& functions) noexcept
    : code_(code),
      function_table_(function_table),
      linker_(linker),
      name_(name),
      module_index_(module_index),
      functions_(functions) {}

void ModuleTranslator::Translate(std::span<const std::byte> code) {
  try {
    TranslateInstructions(code);
  } catch (const diagnostics::ProgramError& error) {
    if (const auto* code = std::get_if<diagnostics::CodeLocation>(&error.Where())) {
      FailInModule(name_, line_, code->byte_offset, error.Reason());
    }
    throw;
  }
}

void ModuleTranslator::TranslateInstructions(std::span<const std::byte> code) {
  for (std::size_t offset = 0; offset < code.size();) {
    if (!std::in_range<std::uint32_t>(offset))
      FailAtCodeOffset(offset, "instruction offset exceeds the u32 source-position range");
    const auto next = distribution_bytecode::DecodeInstruction(
        code, offset, [&](const auto& operation) { Translate(operation, static_cast<std::uint32_t>(offset)); });
    if (reached_eof_) {
      if (next != code.size()) FailAtCodeOffset(offset, "bytes after EOF");
      return;
    }
    offset = next;
  }
  FailAtCodeOffset(code.size(), "missing EOF instruction");
}

void ModuleTranslator::Translate(const file::Line& operation, std::uint32_t) {
  line_ = operation.number;
  if (body_ && !first_body_line_) first_body_line_ = operation.number;
}

void ModuleTranslator::Translate(const file::Eof&, std::uint32_t offset) {
  if (body_) FailAtCodeOffset(offset, "EOF inside a function");
  reached_eof_ = true;
}

template <distribution_bytecode::InstructionOperation Op>
void ModuleTranslator::Translate(const Op& operation, std::uint32_t offset) {
  if constexpr (requires { DirectTarget(operation); }) {
    EmitFields<decltype(DirectTarget(operation))>(operation, offset);
  } else {
    FailAtCodeOffset(offset, std::format("unsupported instruction {}", Op::mnemonic));
  }
}

execution::FunctionBuilder& ModuleTranslator::RequireBody(std::uint32_t offset, std::string_view mnemonic) {
  if (!body_) FailAtCodeOffset(offset, std::format("{} outside a function", mnemonic));
  return *body_;
}

}  // namespace lama::bytecode_translator::detail
