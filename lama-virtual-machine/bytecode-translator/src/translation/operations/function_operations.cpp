#include <utility>

#include "bytecode_translator/translate_modules.hpp"
#include "code/operations/core/control_flow.hpp"
#include "diagnostics/error.hpp"
#include "linking/call_linker.hpp"
#include "translation/module_translator.hpp"

namespace lama::bytecode_translator::detail {

void ModuleTranslator::BeginFunction(std::uint32_t offset, std::uint32_t arguments, std::uint32_t locals,
                                     code::EntryKind entry) {
  if (body_) throw diagnostics::Error("BEGIN inside a function");

  body_.emplace(context_.Operations(),
                linker_.DefineFunction(module_index_, offset, {code::Arity::Exact(arguments), entry}));
  begin_offset_ = offset;
  argument_count_ = arguments;
  local_count_ = locals;
  first_body_line_.reset();
}

void ModuleTranslator::Translate(const file::Begin& operation, std::uint32_t offset) {
  BeginFunction(offset, operation.argument_count, operation.local_count, code::PlainEntry{});
  EmitFields<core::Begin>(operation, offset);
}

void ModuleTranslator::Translate(const file::BeginClosure& operation, std::uint32_t offset) {
  BeginFunction(offset, operation.argument_count, operation.local_count, code::ClosureEntry{operation.capture_count});
  EmitFields<core::BeginClosure>(operation, offset);
}

void ModuleTranslator::Translate(const file::End& operation, std::uint32_t offset) {
  EmitFields<core::End>(operation, offset);

  body_->SetEntryLine(first_body_line_);
  const auto id = body_->Owner();
  result_.updates.push_back({id, std::move(*body_).Finalize()});
  result_.functions.push_back({module_index_, begin_offset_, id});
  body_.reset();
  line_.reset();
}

code::DistributionOffset ModuleTranslator::ConvertOperand(distribution_bytecode::CodeOffset target, Site) noexcept {
  return {target.byte_offset};
}

code::FunctionId ModuleTranslator::ConvertOperand(const distribution_bytecode::FunctionRef& target, Site site) {
  return linker_.ResolveFunction(module_index_, target,
                                 {.offset = {site.offset},
                                  .emitted = body_->Position(),
                                  .owner = body_->Owner(),
                                  .entry = {begin_offset_},
                                  .line = line_,
                                  .mnemonic = site.mnemonic});
}

}  // namespace lama::bytecode_translator::detail
