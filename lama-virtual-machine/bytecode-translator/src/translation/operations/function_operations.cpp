#include <utility>

#include "diagnostics.hpp"
#include "execution/operations/core_operations.hpp"
#include "execution/vm/vm.hpp"
#include "linking/call_linker.hpp"
#include "translation/module_translator.hpp"

namespace lama::bytecode_translator::detail {

void ModuleTranslator::Translate(const file::Begin& operation, std::uint32_t offset) {
  if (body_) FailAtCodeOffset(offset, "BEGIN inside a function");

  body_.emplace(vm_.Operations(), linker_.FunctionAt(module_index_, offset));
  begin_offset_ = offset;
  EmitFields<core::Begin>(operation, offset);
}

void ModuleTranslator::Translate(const file::End& operation, std::uint32_t offset) {
  EmitFields<core::End>(operation, offset);

  const auto id = body_->Owner();
  const auto body = std::move(*body_).Finalize();
  const auto entry = vm_.Code().Append(body);
  vm_.Functions().Publish(id, vm_.Code(), entry);
  functions_.push_back({module_index_, begin_offset_, id});
  body_.reset();
}

execution::FunctionId ModuleTranslator::ConvertOperand(const distribution_bytecode::FunctionRef& target,
                                                       std::uint32_t offset, std::string_view mnemonic) {
  return linker_.ResolveFunction(module_index_, target, {.offset = offset, .line = line_, .mnemonic = mnemonic});
}

}  // namespace lama::bytecode_translator::detail
