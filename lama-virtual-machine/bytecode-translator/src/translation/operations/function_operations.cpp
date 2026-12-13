#include <utility>

#include "bytecode_translator/translate_modules.hpp"
#include "code/operations/core/control_flow.hpp"
#include "diagnostics/error.hpp"
#include "linking/call_linker.hpp"
#include "translation/module_translator.hpp"

namespace lama::bytecode_translator::detail {

void ModuleTranslator::Translate(const file::Begin& operation, std::uint32_t offset) {
  if (body_) throw diagnostics::Error("BEGIN inside a function");

  body_.emplace(operations_, linker_.DefineFunction(module_index_, offset, operation.argument_count));
  begin_offset_ = offset;
  argument_count_ = operation.argument_count;
  local_count_ = operation.local_count;
  first_body_line_.reset();
  EmitFields<core::Begin>(operation, offset);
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

code::DistributionOffset ModuleTranslator::ConvertOperand(distribution_bytecode::CodeOffset target, std::uint32_t,
                                                          std::string_view) noexcept {
  return {target.byte_offset};
}

code::FunctionId ModuleTranslator::ConvertOperand(const distribution_bytecode::FunctionRef& target,
                                                  std::uint32_t offset, std::string_view mnemonic) {
  return linker_.ResolveFunction(module_index_, target,
                                 {.offset = {offset},
                                  .emitted = body_->Position(),
                                  .owner = body_->Owner(),
                                  .entry = {begin_offset_},
                                  .line = line_,
                                  .mnemonic = mnemonic});
}

}  // namespace lama::bytecode_translator::detail
