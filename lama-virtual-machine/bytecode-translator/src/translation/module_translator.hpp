#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include <boost/pfr/core.hpp>

#include "bytecode_format/operands.hpp"
#include "bytecode_loader/string_table.hpp"
#include "code/functions/function_builder.hpp"
#include "code/functions/function_signature.hpp"
#include "code/functions/function_update.hpp"
#include "code/operations/core_operations.hpp"
#include "code/program_context.hpp"
#include "diagnostics/error.hpp"
#include "distribution_bytecode/instruction.hpp"
#include "linking/module_linker.hpp"

namespace lama::bytecode_translator {
struct ModuleTranslationInput;
}  // namespace lama::bytecode_translator

namespace lama::bytecode_translator::detail {

namespace file = distribution_bytecode::op;
namespace core = code::core;

class ModuleTranslator {
 public:
  ModuleTranslator(code::ProgramContext context, ModuleLinker& linker, const ModuleTranslationInput& input,
                   std::size_t module_index, std::uint32_t literal_base,
                   std::vector<code::FunctionUpdate>& updates) noexcept;

  void Translate(std::span<const std::byte> code);

 private:
  // Emit the operands in file order after applying conversions.
  static auto DirectTarget(const file::Const&) -> core::Const;
  static auto DirectTarget(const file::Barray&) -> core::BuildArray;
  static auto DirectTarget(const file::Sexp&) -> core::BuildSexp;
  static auto DirectTarget(const file::Elem&) -> core::Elem;
  static auto DirectTarget(const file::Sta&) -> core::Sta;
  static auto DirectTarget(const file::pattern::Tag&) -> core::Tag;
  static auto DirectTarget(const file::pattern::Array&) -> core::Array;
  static auto DirectTarget(const file::pattern::IsString&) -> core::IsString;
  static auto DirectTarget(const file::pattern::IsStrCmp&) -> core::IsStrCmp;
  static auto DirectTarget(const file::pattern::IsArray&) -> core::IsArray;
  static auto DirectTarget(const file::pattern::IsSexp&) -> core::IsSexp;
  static auto DirectTarget(const file::pattern::IsBoxed&) -> core::IsBoxed;
  static auto DirectTarget(const file::pattern::IsUnboxed&) -> core::IsUnboxed;
  static auto DirectTarget(const file::pattern::IsClosure&) -> core::IsClosure;
  static auto DirectTarget(const file::pattern::Fail&) -> core::Fail;
  static auto DirectTarget(const file::pattern::FailKeep&) -> core::FailKeep;
  static auto DirectTarget(const file::Jump&) -> core::Jump;
  static auto DirectTarget(const file::JumpZero&) -> core::JumpZero;
  static auto DirectTarget(const file::JumpNonzero&) -> core::JumpNonzero;
  static auto DirectTarget(const file::Call&) -> core::Call;
  static auto DirectTarget(const file::Closure&) -> core::Closure;
  static auto DirectTarget(const file::CallClosure&) -> core::CallClosure;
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
  static auto DirectTarget(const file::LoadLocal&) -> core::LoadFrame;
  static auto DirectTarget(const file::StoreLocal&) -> core::StoreFrame;
  static auto DirectTarget(const file::LoadArgument&) -> core::LoadFrame;
  static auto DirectTarget(const file::StoreArgument&) -> core::StoreFrame;
  static auto DirectTarget(const file::LoadCapture&) -> core::LoadCapture;
  static auto DirectTarget(const file::StoreCapture&) -> core::StoreCapture;

  // Dedicated handlers for operations that do not map directly to one fixed opcode.
  void Translate(const file::LoadGlobal& operation, std::uint32_t offset);
  void Translate(const file::StoreGlobal& operation, std::uint32_t offset);
  void Translate(const file::StringLiteral& operation, std::uint32_t offset);
  void Translate(const file::Begin& operation, std::uint32_t offset);
  void Translate(const file::BeginClosure& operation, std::uint32_t offset);
  void Translate(const file::End& operation, std::uint32_t offset);
  void Translate(const file::Line& operation, std::uint32_t offset);
  void Translate(const file::Eof&, std::uint32_t offset);

  template <distribution_bytecode::InstructionOperation Op>
  void Translate(const Op& operation, std::uint32_t offset);

  template <typename Target, distribution_bytecode::InstructionOperation Op>
  void EmitFields(const Op& operation, std::uint32_t offset);

  struct Site {
    std::uint32_t offset;
    std::string_view mnemonic;
  };

  template <typename Regular, typename Native>
  void TranslateGlobal(const distribution_bytecode::GlobalRef& ref, Site site);

  ModuleLinker::ReferenceSite ReferenceAt(Site site) const noexcept;

  // One conversion per file operand type, shared by all direct translations.
  static auto ConvertOperand(std::integral auto value, Site) noexcept { return value; }
  auto ConvertOperand(const distribution_bytecode::FunctionRef&, Site) -> code::FunctionId;
  static auto ConvertOperand(distribution_bytecode::CodeOffset, Site) noexcept -> code::DistributionOffset;
  auto ConvertOperand(distribution_bytecode::StringRef, Site) const -> code::SexpTag;
  auto ConvertOperand(const distribution_bytecode::GlobalRef&, Site) const -> GlobalTarget;
  auto ConvertOperand(distribution_bytecode::LocalSlot, Site) const -> std::uint32_t;
  auto ConvertOperand(distribution_bytecode::ArgumentSlot, Site) const -> std::uint32_t;
  static auto ConvertOperand(distribution_bytecode::CaptureSlot slot, Site) noexcept { return slot.index; }
  auto ConvertOperand(const distribution_bytecode::CaptureList&, Site) -> code::CapturePlanId;

  void BeginFunction(std::uint32_t offset, std::uint32_t arguments, std::uint32_t locals, code::EntryKind entry);
  code::FunctionBuilder& RequireBody(std::string_view mnemonic);
  code::SourcePosition SourceAt(std::size_t offset) const;

  std::optional<diagnostics::FunctionInfo> CurrentFunction() const;
  void AddDecodingFrame(diagnostics::Error& error, std::size_t offset, std::size_t code_size) const;
  void AddTranslationFrame(diagnostics::Error& error, std::size_t offset) const;

  const code::ProgramContext context_;
  ModuleLinker& linker_;
  std::string_view name_;
  const bytecode_loader::StringTable& strings_;
  std::uint32_t literal_base_;
  std::size_t module_index_;
  std::vector<code::FunctionUpdate>& updates_;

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
  const Site site{offset, Op::mnemonic};
  const auto convert = [&](const auto&... fields) {
    // Resolve references and report errors in file order.
    return std::tuple{ConvertOperand(fields, site)...};
  };
  auto inputs = std::apply(convert, boost::pfr::structure_tie(operation));
  static_assert(std::same_as<decltype(inputs), typename decltype(Target::operands)::Inputs>,
                "converted file operands must match the executable instruction");

  std::apply([&](auto... values) { body.EmitAt(SourceAt(offset), Target{}, values...); }, inputs);
}

}  // namespace lama::bytecode_translator::detail
