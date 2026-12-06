#include "bytecode_translator/prepare_modules.hpp"

#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>

#include <boost/pfr/core.hpp>

#include "bytecode_loader/bytecode_module.hpp"
#include "distribution_bytecode/instruction_decoder.hpp"
#include "execution/code/function_builder.hpp"
#include "execution/operations/core_operations.hpp"
#include "execution/vm/vm.hpp"

namespace lama::bytecode_translator {
namespace {

namespace file = distribution_bytecode::op;
namespace core = execution::core;

[[noreturn]] void Fail(std::size_t offset, std::string_view reason) {
  throw std::runtime_error(std::format("code at 0x{:08x}: {}", offset, reason));
}

class ModuleTranslator {
 public:
  ModuleTranslator(execution::Vm& vm, std::string_view name, std::size_t module_index,
                   std::vector<PreparedFunction>& functions) noexcept
      : vm_(vm), name_(name), module_index_(module_index), functions_(functions) {}

  void Translate(std::span<const std::byte> code);

 private:
  // Direct mappings for operations with matching operands, resolved at compile time.
  static auto DirectTarget(const file::Const&) -> core::Const;

  void Translate(const file::Begin& operation, std::uint32_t offset);
  void Translate(const file::End& operation, std::uint32_t offset);
  void Translate(const file::Line& operation, std::uint32_t) { line_ = operation.number; }
  void Translate(const file::Eof&, std::uint32_t offset);

  template <distribution_bytecode::InstructionOperation Op>
  void Translate(const Op& operation, std::uint32_t offset);

  template <typename Target, distribution_bytecode::InstructionOperation Op>
  void EmitFields(const Op& operation, std::uint32_t offset);

  execution::Vm& vm_;
  std::string_view name_;
  std::size_t module_index_;
  std::vector<PreparedFunction>& functions_;

  std::optional<execution::FunctionBuilder> body_;
  std::uint32_t begin_offset_{};
  std::optional<std::uint32_t> line_;
  bool reached_eof_{};
};

void ModuleTranslator::Translate(std::span<const std::byte> code) {
  for (std::size_t offset = 0; offset < code.size();) {
    if (!std::in_range<std::uint32_t>(offset)) Fail(offset, "instruction offset exceeds the u32 source-position range");
    const auto next = distribution_bytecode::DecodeInstruction(
        code, offset, [&](const auto& operation) { Translate(operation, static_cast<std::uint32_t>(offset)); });
    if (reached_eof_) {
      if (next != code.size()) Fail(offset, "bytes after EOF");
      return;
    }
    offset = next;
  }
  Fail(code.size(), "missing EOF instruction");
}

void ModuleTranslator::Translate(const file::Begin& operation, std::uint32_t offset) {
  if (body_) Fail(offset, "BEGIN inside a function");

  body_.emplace(vm_.Operations(), vm_.Functions().Register());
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

void ModuleTranslator::Translate(const file::Eof&, std::uint32_t offset) {
  if (body_) Fail(offset, "EOF inside a function");
  reached_eof_ = true;
}

template <distribution_bytecode::InstructionOperation Op>
void ModuleTranslator::Translate(const Op& operation, std::uint32_t offset) {
  if constexpr (requires { DirectTarget(operation); }) {
    EmitFields<decltype(DirectTarget(operation))>(operation, offset);
  } else {
    Fail(offset, std::format("unsupported instruction {}", Op::mnemonic));
  }
}

template <typename Target, distribution_bytecode::InstructionOperation Op>
void ModuleTranslator::EmitFields(const Op& operation, std::uint32_t offset) {
  if (!body_) Fail(offset, std::format("{} outside a function", Op::mnemonic));

  auto source = execution::SourcePosition{std::string(name_), offset, line_};
  std::apply([&](const auto&... fields) { body_->EmitAt(std::move(source), Target{}, fields...); },
             boost::pfr::structure_tie(operation));
}

}  // namespace

std::vector<PreparedFunction> PrepareModules(execution::Vm& vm, std::span<const NamedBytecodeModule> modules) {
  std::vector<PreparedFunction> functions;
  for (std::size_t i = 0; i < modules.size(); ++i) {
    const auto& input = modules[i];
    try {
      ModuleTranslator(vm, input.name, i, functions).Translate(input.module.code);
    } catch (const std::runtime_error& error) {
      throw std::runtime_error(std::format("module '{}': {}", input.name, error.what()));
    }
  }
  return functions;
}

}  // namespace lama::bytecode_translator
