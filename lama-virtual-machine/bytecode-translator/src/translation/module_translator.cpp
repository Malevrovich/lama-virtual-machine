#include "module_translator.hpp"

#include <optional>
#include <utility>

#include "bytecode_loader/bytecode_module.hpp"
#include "bytecode_translator/translate_modules.hpp"
#include "diagnostics/error.hpp"
#include "distribution_bytecode/instruction_decoder.hpp"
#include "linking/module_linker.hpp"
#include "runtime/runtime_abi.hpp"

namespace lama::bytecode_translator::detail {

ModuleTranslator::ModuleTranslator(code::ProgramContext context, ModuleLinker& linker,
                                   const ModuleTranslationInput& input, std::size_t module_index,
                                   std::uint32_t literal_base, std::vector<code::FunctionUpdate>& updates) noexcept
    : context_(context),
      linker_(linker),
      name_(input.name),
      strings_(input.module.strings),
      literal_base_(literal_base),
      module_index_(module_index),
      updates_(updates) {}

ModuleLinker::ReferenceSite ModuleTranslator::ReferenceAt(Site site) const noexcept {
  return {.offset = {site.offset},
          .emitted = body_->Position(),
          .owner = body_->Owner(),
          .entry = {begin_offset_},
          .line = line_,
          .mnemonic = site.mnemonic};
}

code::SourcePosition ModuleTranslator::SourceAt(std::size_t offset) const {
  return {std::string(name_), diagnostics::DistributionOffset{offset}, line_};
}

void ModuleTranslator::Translate(std::span<const std::byte> code) {
  std::size_t offset = 0;
  const auto translate = [&](const auto& operation) {
    try {
      const auto start = body_ ? std::optional{body_->Position()} : std::nullopt;
      Translate(operation, static_cast<std::uint32_t>(offset));
      if (body_ && start == body_->Position()) body_->EmitEmptyAt(SourceAt(offset));
    } catch (diagnostics::Error& error) {
      AddTranslationFrame(error, offset);
      throw;
    }
  };

  try {
    while (offset < code.size()) {
      if (!std::in_range<std::uint32_t>(offset))
        throw diagnostics::Error("instruction offset exceeds the u32 source-position range");
      const auto next = distribution_bytecode::DecodeInstruction(code, offset, translate);
      if (reached_eof_) {
        if (next != code.size()) throw diagnostics::Error("bytes after EOF");
        return;
      }
      offset = next;
    }
    throw diagnostics::Error("missing EOF instruction");
  } catch (diagnostics::Error& error) {
    AddDecodingFrame(error, offset, code.size());
    throw;
  }
}

std::optional<diagnostics::FunctionInfo> ModuleTranslator::CurrentFunction() const {
  if (!body_) return std::nullopt;
  return linker_.Describe(module_index_, body_->Owner(), diagnostics::DistributionOffset{begin_offset_});
}

void ModuleTranslator::AddDecodingFrame(diagnostics::Error& error, std::size_t offset, std::size_t code_size) const {
  error.AddFrame<diagnostics::DistributionSite>(diagnostics::Stage::kDecoding, [&](auto site) {
    auto at = site.value_or(diagnostics::DistributionSite{{offset}}).ToLocation(name_);
    if (offset != code_size) at.source->line = line_;
    at.function = CurrentFunction();
    return at;
  });
}

void ModuleTranslator::AddTranslationFrame(diagnostics::Error& error, std::size_t offset) const {
  error.AddFrame<code::BodyOffset>(diagnostics::Stage::kTranslation, [&](auto site) {
    return diagnostics::Location{
        .source = site ? body_->Positions().SourceAt(*site) : SourceAt(offset),
        .executable = site,
        .function = CurrentFunction(),
    };
  });
}

code::SexpTag ModuleTranslator::ConvertOperand(distribution_bytecode::StringRef tag, Site) const {
  // SEXP and TAG use a constructor name. STRING resolves its literal separately below.
  return {LtagHash(strings_.Get(tag.byte_offset))};
}

void ModuleTranslator::Translate(const file::StringLiteral& operation, std::uint32_t offset) {
  auto& body = RequireBody(operation.mnemonic);
  const auto [index, start] = strings_.Locate(operation.value.byte_offset);
  const code::LiteralId literal{literal_base_ + index};
  if (start == 0) {
    body.EmitAt(SourceAt(offset), core::String{}, literal);
  } else {
    body.EmitAt(SourceAt(offset), core::StringSuffix{}, literal, start);
  }
}

void ModuleTranslator::Translate(const file::Line& operation, std::uint32_t) {
  line_ = operation.number;
  if (body_ && !first_body_line_) first_body_line_ = operation.number;
}

void ModuleTranslator::Translate(const file::Eof&, std::uint32_t) {
  if (body_) throw diagnostics::Error("EOF inside a function");
  reached_eof_ = true;
}

template <distribution_bytecode::InstructionOperation Op>
void ModuleTranslator::Translate(const Op& operation, std::uint32_t offset) {
  if constexpr (requires { DirectTarget(operation); }) {
    EmitFields<decltype(DirectTarget(operation))>(operation, offset);
  } else {
    throw diagnostics::Error("unsupported instruction {}", Op::mnemonic);
  }
}

code::FunctionBuilder& ModuleTranslator::RequireBody(std::string_view mnemonic) {
  if (!body_) throw diagnostics::Error("{} outside a function", mnemonic);
  return *body_;
}

}  // namespace lama::bytecode_translator::detail
