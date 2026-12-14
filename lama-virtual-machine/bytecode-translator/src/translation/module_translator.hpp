#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>

#include <boost/pfr/core.hpp>

#include "bytecode_format/operands.hpp"
#include "bytecode_loader/string_table.hpp"
#include "code/functions/function_builder.hpp"
#include "code/operations/core_operations.hpp"
#include "diagnostics/error.hpp"
#include "distribution_bytecode/instruction.hpp"

namespace lama::code {
class OperationRegistry;
}  // namespace lama::code

namespace lama::bytecode_translator {
struct ModuleTranslationInput;
struct TranslatedModules;
}  // namespace lama::bytecode_translator

namespace lama::bytecode_translator::detail {

namespace file = distribution_bytecode::op;
namespace core = code::core;

class CallLinker;

class ModuleTranslator {
 public:
  ModuleTranslator(const code::OperationRegistry& operations, CallLinker& linker, const ModuleTranslationInput& input,
                   std::size_t module_index, std::uint32_t literal_base, TranslatedModules& result) noexcept;

  void Translate(std::span<const std::byte> code);

 private:
  // Emit the operands in file order after applying conversions.
  static auto DirectTarget(const file::Const&) -> core::Const;
  static auto DirectTarget(const file::Barray&) -> core::BuildArray;
  static auto DirectTarget(const file::Elem&) -> core::Elem;
  static auto DirectTarget(const file::Sta&) -> core::Sta;
  static auto DirectTarget(const file::pattern::IsString&) -> core::IsString;
  static auto DirectTarget(const file::pattern::IsStrCmp&) -> core::IsStrCmp;
  static auto DirectTarget(const file::Jump&) -> core::Jump;
  static auto DirectTarget(const file::JumpZero&) -> core::JumpZero;
  static auto DirectTarget(const file::JumpNonzero&) -> core::JumpNonzero;
  static auto DirectTarget(const file::Call&) -> core::Call;
  static auto DirectTarget(const file::Add&) -> core::Add;
  static auto DirectTarget(const file::Sub&) -> core::Sub;
  static auto DirectTarget(const file::Mul&) -> core::Mul;
  static auto DirectTarget(const file::Div&) -> core::Div;
  static auto DirectTarget(const file::Mod&) -> core::Mod;
  static auto DirectTarget(const file::Lt&) -> core::Lt;
  static auto DirectTarget(const file::Le&) -> core::Le;
  static auto DirectTarget(const file::Gt&) -> core::Gt;
  static auto DirectTarget(const file::Ge&) -> core::Ge;
  static auto DirectTarget(const file::Eq&) -> core::Eq;
  static auto DirectTarget(const file::Ne&) -> core::Ne;
  static auto DirectTarget(const file::And&) -> core::And;
  static auto DirectTarget(const file::Or&) -> core::Or;
  static auto DirectTarget(const file::Drop&) -> core::Drop;
  static auto DirectTarget(const file::Dup&) -> core::Dup;
  static auto DirectTarget(const file::Swap&) -> core::Swap;
  static auto DirectTarget(const file::LoadGlobal&) -> core::LoadGlobal;
  static auto DirectTarget(const file::StoreGlobal&) -> core::StoreGlobal;
  static auto DirectTarget(const file::LoadLocal&) -> core::LoadFrame;
  static auto DirectTarget(const file::StoreLocal&) -> core::StoreFrame;
  static auto DirectTarget(const file::LoadArgument&) -> core::LoadFrame;
  static auto DirectTarget(const file::StoreArgument&) -> core::StoreFrame;

  // Dedicated handlers for operations that do not map directly to one fixed opcode.
  void Translate(const file::StringLiteral& operation, std::uint32_t offset);
  void Translate(const file::Begin& operation, std::uint32_t offset);
  void Translate(const file::End& operation, std::uint32_t offset);
  void Translate(const file::Line& operation, std::uint32_t offset);
  void Translate(const file::Eof&, std::uint32_t offset);

  template <distribution_bytecode::InstructionOperation Op>
  void Translate(const Op& operation, std::uint32_t offset);

  template <typename Target, distribution_bytecode::InstructionOperation Op>
  void EmitFields(const Op& operation, std::uint32_t offset);

  template <typename Operand>
  static const Operand& ConvertOperand(const Operand& operand, std::uint32_t, std::string_view) noexcept;
  static code::DistributionOffset ConvertOperand(distribution_bytecode::CodeOffset target, std::uint32_t,
                                                 std::string_view) noexcept;
  code::FunctionId ConvertOperand(const distribution_bytecode::FunctionRef& target, std::uint32_t offset,
                                  std::string_view mnemonic);
  std::uint32_t ConvertOperand(const distribution_bytecode::GlobalRef& slot, std::uint32_t offset,
                               std::string_view mnemonic) const;
  std::uint32_t ConvertOperand(distribution_bytecode::LocalSlot slot, std::uint32_t offset,
                               std::string_view mnemonic) const;
  std::uint32_t ConvertOperand(distribution_bytecode::ArgumentSlot slot, std::uint32_t offset,
                               std::string_view mnemonic) const;

  code::FunctionBuilder& RequireBody(std::string_view mnemonic);
  code::SourcePosition SourceAt(std::size_t offset) const;

  std::optional<diagnostics::FunctionInfo> CurrentFunction() const;
  void AddDecodingFrame(diagnostics::Error& error, std::size_t offset, std::size_t code_size) const;
  void AddTranslationFrame(diagnostics::Error& error, std::size_t offset) const;

  const code::OperationRegistry& operations_;
  CallLinker& linker_;
  std::string_view name_;
  const bytecode_loader::StringTable& strings_;
  std::uint32_t literal_base_;
  std::size_t module_index_;
  std::uint32_t globals_base_;
  std::uint32_t globals_count_;
  TranslatedModules& result_;

  std::optional<code::FunctionBuilder> body_;
  std::uint32_t begin_offset_{};
  std::uint32_t argument_count_{};
  std::uint32_t local_count_{};
  std::optional<std::uint32_t> line_;
  std::optional<std::uint32_t> first_body_line_;
  bool reached_eof_{};
};

template <typename Target, distribution_bytecode::InstructionOperation Op>
void ModuleTranslator::EmitFields(const Op& operation, std::uint32_t offset) {
  auto& body = RequireBody(Op::mnemonic);
  std::apply(
      [&](const auto&... fields) {
        body.EmitAt(SourceAt(offset), Target{}, ConvertOperand(fields, offset, Op::mnemonic)...);
      },
      boost::pfr::structure_tie(operation));
}

template <typename Operand>
const Operand& ModuleTranslator::ConvertOperand(const Operand& operand, std::uint32_t, std::string_view) noexcept {
  return operand;
}

}  // namespace lama::bytecode_translator::detail
