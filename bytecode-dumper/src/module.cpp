#include "dumper/module.hpp"

#include <type_traits>
#include <unordered_map>
#include <utility>

#include "diagnostics/error.hpp"
#include "distribution_bytecode/instruction_decoder.hpp"
#include "site.hpp"

namespace lama::dumper {
namespace {

class SequenceDecoder {
 public:
  explicit SequenceDecoder(std::span<const std::byte> code) noexcept(
      std::is_nothrow_default_constructible_v<decltype(indices_)>)
      : code_(code) {}

  InstructionSequence Decode() {
    std::size_t offset = 0;
    try {
      while (offset < code_.size()) {
        auto decoded = distribution_bytecode::DecodeInstruction(code_, offset);
        auto instruction =
            std::visit([&](auto&& operation) { return Convert(std::move(operation)); }, decoded.operation);
        indices_.emplace(offset, InstructionIndex{entries_.size()});
        entries_.push_back({offset, std::move(instruction)});
        if (entries_.back().instruction.Is<op::Eof>()) {
          if (decoded.next_offset != code_.size()) throw diagnostics::Error("bytes after EOF");
          ResolveTargets();
          return InstructionSequence(std::move(entries_));
        }
        offset = decoded.next_offset;
      }
      throw diagnostics::Error("missing EOF instruction");
    } catch (diagnostics::Error& error) {
      error.Refine<diagnostics::DistributionSite>([&](auto site) {
        const auto instruction = site.value_or(diagnostics::DistributionSite{{offset}});
        auto at = InstructionSite(entries_, instruction.offset.value);
        if (instruction.file_offset) at.file = diagnostics::FileLocation{{}, instruction.file_offset};
        if (instruction.offset.value == code_.size()) at.source->line.reset();
        return at;
      });
      throw;
    }
  }

 private:
  struct Target {
    std::size_t source_index;
    std::uint32_t byte_offset;
  };

  InstructionIndex LocalTarget(distribution_bytecode::CodeOffset offset) {
    targets_.push_back({entries_.size(), offset.byte_offset});
    return {};  // Resolved after all instruction boundaries are known.
  }

  FunctionRef ConvertFunction(const distribution_bytecode::FunctionRef& ref) {
    if (const auto* local = std::get_if<distribution_bytecode::CodeOffset>(&ref)) return LocalTarget(*local);
    return std::get<ExternalSymbol>(ref);
  }

  template <typename Op>
    requires requires { Op::condition; }
  Instruction Convert(Op operation) {
    using Resolved = typename detail::ResolvedOperation<Op>::Type;
    return Instruction{Resolved{LocalTarget(operation.target)}};
  }

  Instruction Convert(distribution_bytecode::op::Call operation) {
    return Instruction{op::Call{ConvertFunction(operation.target), operation.argument_count}};
  }

  Instruction Convert(distribution_bytecode::op::Closure operation) {
    return Instruction{op::Closure{ConvertFunction(operation.target), std::move(operation.captures)}};
  }

  template <typename Op>
    requires(!requires { Op::condition; })
  Instruction Convert(Op operation) noexcept(noexcept(Instruction{std::move(operation)})) {
    return Instruction{std::move(operation)};
  }

  void ResolveTargets() {
    for (const auto& target : targets_) {
      auto& source = entries_[target.source_index];
      const auto it = indices_.find(target.byte_offset);
      if (it == indices_.end()) {
        throw diagnostics::Error("target 0x{:08x} is not an instruction boundary", target.byte_offset)
            .At(InstructionSite(entries_, source.byte_offset));
      }
      source.instruction.Visit([&](auto& operation) noexcept {
        if constexpr (requires { operation.target = it->second; }) {
          operation.target = it->second;
        }
      });
    }
  }

  std::span<const std::byte> code_;
  std::vector<Target> targets_;
  std::unordered_map<std::size_t, InstructionIndex> indices_;
  std::vector<InstructionSequence::Entry> entries_;
};

void ResolveExports(Module& module, const BytecodeModule& raw) {
  for (const auto& symbol : raw.public_symbols) {
    Module::PublicSymbol entry{symbol.name, {}, symbol.record};
    if (const auto* slot = std::get_if<GlobalSlot>(&symbol.target)) {
      entry.target = *slot;
    } else {
      const auto offset = std::get<distribution_bytecode::CodeOffset>(symbol.target).byte_offset;
      const auto it = module.code.FindByOffset(offset);
      if (it == module.code.end()) {
        throw diagnostics::Error("public function {} at {} does not point to an instruction boundary", entry.name,
                                 offset)
            .At({.file = diagnostics::FileLocation{{}, symbol.record},
                 .source = diagnostics::SourcePosition{"", diagnostics::DistributionOffset{offset}}});
      }
      entry.target = InstructionIndex{static_cast<std::size_t>(it - module.code.begin())};
    }
    module.public_symbols.push_back(std::move(entry));
  }
}

}  // namespace

Module DecodeModule(const BytecodeModule& raw) {
  Module module;
  module.version = raw.version;
  module.globals_count = raw.globals_count;
  module.strings = raw.strings;
  module.imports = raw.imports;
  module.code = SequenceDecoder(raw.code).Decode();
  ResolveExports(module, raw);
  return module;
}

Module LoadModule(const std::filesystem::path& path) {
  const auto raw = LoadBytecodeModule(path);
  auto stage = diagnostics::Stage::kDecoding;
  try {
    auto module = DecodeModule(raw);
    stage = diagnostics::Stage::kVerification;
    ValidateModule(module);
    return module;
  } catch (diagnostics::Error& error) {
    error.AddFrame<diagnostics::Location>(stage, [&](auto saved) {
      auto at = std::move(saved).value_or(diagnostics::Location{});
      at.AttachFile(path);
      const auto name = path.stem().string();
      if (at.source) at.source->module = name;
      if (at.function && at.function->entry) {
        auto& function = *at.function;
        function.module = name;
        if (function.entry->value == 0) function.name = name + ".__entry_point";
        for (const auto& symbol : raw.public_symbols) {
          const auto* target = std::get_if<distribution_bytecode::CodeOffset>(&symbol.target);
          if (target && target->byte_offset == function.entry->value) {
            function.name = name + "." + symbol.name;
            break;
          }
        }
      }
      return at;
    });
    throw;
  }
}

}  // namespace lama::dumper
