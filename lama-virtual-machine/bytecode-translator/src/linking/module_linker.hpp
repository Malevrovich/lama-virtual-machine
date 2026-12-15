#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "bytecode_format/operands.hpp"
#include "code/identifiers.hpp"
#include "diagnostics/error.hpp"
#include "linking/symbol_table.hpp"

namespace lama::code {
class FunctionTable;
struct FunctionSignature;
struct FunctionUpdate;
struct ProgramContext;
}  // namespace lama::code

namespace lama::bytecode_translator {
struct ModuleTranslationInput;
}  // namespace lama::bytecode_translator

namespace lama::bytecode_translator::detail {

class ModuleLinker {
 public:
  struct ReferenceSite {
    diagnostics::DistributionOffset offset;
    diagnostics::BodyOffset emitted;
    code::FunctionId owner;
    diagnostics::DistributionOffset entry;
    std::optional<std::uint32_t> line;
    std::string_view mnemonic;
  };

  ModuleLinker(const code::ProgramContext& context, std::span<const ModuleTranslationInput> modules,
               std::vector<code::FunctionUpdate>& updates);

  code::FunctionId DefineFunction(std::size_t module, std::uint32_t offset, code::FunctionSignature signature);
  code::FunctionId ResolveFunction(std::size_t module, const distribution_bytecode::FunctionRef& target,
                                   ReferenceSite site);

  GlobalTarget ResolveGlobal(std::size_t module, const distribution_bytecode::GlobalRef& target,
                             ReferenceSite site) const;

  diagnostics::FunctionInfo Describe(std::size_t module, code::FunctionId owner,
                                     diagnostics::DistributionOffset entry) const;

  /// @brief Checks outstanding references and returns the function defined at offset zero.
  code::FunctionId FinishModule(std::size_t module) const;

 private:
  using Exports = std::map<std::string_view, SymbolTable>;

  struct Target {
    code::FunctionId id;
    std::optional<std::string_view> export_name;
    std::optional<diagnostics::FileOffset> export_record;
    std::optional<ReferenceSite> first_reference;
  };

  struct ModuleBindings {
    std::map<std::uint32_t, Target> targets;
    SymbolTable visible;
  };

  diagnostics::Location ReferenceLocation(std::size_t module, const ReferenceSite& site) const;
  Exports BuildExports(std::vector<code::FunctionUpdate>& updates);
  SymbolTable RegisterExports(std::size_t module);
  SymbolTable RegisterStd(std::vector<code::FunctionUpdate>& updates);
  std::string_view ExternalName(std::size_t module, distribution_bytecode::ExternalSymbol symbol,
                                ReferenceSite site) const;

  void VerifyTargets(std::size_t module) const;
  Target& ReserveTarget(std::size_t module, std::uint32_t offset);

  code::FunctionTable& functions_;
  std::span<const ModuleTranslationInput> modules_;
  std::vector<ModuleBindings> bindings_;
};

}  // namespace lama::bytecode_translator::detail
