#include <utility>

#include "diagnostics.hpp"
#include "code/code/code_store.hpp"
#include "code/code/function_table.hpp"
#include "code/operations/core/control_flow.hpp"
#include "linking/call_linker.hpp"
#include "translation/module_translator.hpp"

namespace lama::bytecode_translator::detail {

void ModuleTranslator::Translate(const file::Begin& operation, std::uint32_t offset) {
  if (body_) FailAtCodeOffset(offset, "BEGIN inside a function");

  body_.emplace(code_.Operations(), linker_.FunctionAt(module_index_, offset));
  begin_offset_ = offset;
  first_body_line_.reset();
  EmitFields<core::Begin>(operation, offset);
}

void ModuleTranslator::Translate(const file::End& operation, std::uint32_t offset) {
  EmitFields<core::End>(operation, offset);

  body_->SetEntryLine(first_body_line_);
  const auto id = body_->Owner();
  const auto body = std::move(*body_).Finalize();
  const auto entry = code_.Append(body);
  function_table_.Publish(id, code_, entry);
  functions_.push_back({module_index_, begin_offset_, id});
  body_.reset();
  line_.reset();
}

execution::FunctionId ModuleTranslator::ConvertOperand(const distribution_bytecode::FunctionRef& target,
                                                       std::uint32_t offset, std::string_view mnemonic) {
  return linker_.ResolveFunction(module_index_, target, {.offset = offset, .line = line_, .mnemonic = mnemonic});
}

}  // namespace lama::bytecode_translator::detail
