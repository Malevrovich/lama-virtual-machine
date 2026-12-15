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

namespace lama::code {
class FunctionTable;
struct FunctionSignature;
struct FunctionUpdate;
}  // namespace lama::code

namespace lama::bytecode_translator {
struct ModuleTranslationInput;
}  // namespace lama::bytecode_translator

namespace lama::bytecode_translator::detail {

class CallLinker {
 public:
  struct ReferenceSite {
    diagnostics::DistributionOffset offset;
    diagnostics::BodyOffset emitted;
    code::FunctionId owner;
    diagnostics::DistributionOffset entry;
    std::optional<std::uint32_t> line;
    std::string_view mnemonic;
  };

  CallLinker(code::FunctionTable& functions, std::span<const ModuleTranslationInput> modules,
             std::vector<code::FunctionUpdate>& updates);

  code::FunctionId DefineFunction(std::size_t module, std::uint32_t offset, code::FunctionSignature signature);
  code::FunctionId ResolveFunction(std::size_t module, const distribution_bytecode::FunctionRef& target,
                                   ReferenceSite site);

  diagnostics::FunctionInfo Describe(std::size_t module, code::FunctionId owner,
                                     diagnostics::DistributionOffset entry) const;
  void VerifyTargets(std::size_t module) const;

 private:
  using Names = std::map<std::string_view, code::FunctionId>;
  using Exports = std::map<std::string_view, Names>;

  struct Target {
    code::FunctionId id;
    std::optional<std::string_view> export_name;
    std::optional<diagnostics::FileOffset> export_record;
    std::optional<ReferenceSite> first_reference;
  };

  struct ModuleBindings {
    std::map<std::uint32_t, Target> targets;
    Names visible_names;
  };

  diagnostics::Location ReferenceLocation(std::size_t module, const ReferenceSite& site) const;
  Exports BuildExports(std::vector<code::FunctionUpdate>& updates);
  Names RegisterExports(std::size_t module);
  Names RegisterStd(std::vector<code::FunctionUpdate>& updates);
  void ImportFunctions(std::size_t module, const Exports& exports);

  Target& ReserveTarget(std::size_t module, std::uint32_t offset);

  code::FunctionTable& functions_;
  std::span<const ModuleTranslationInput> modules_;
  std::vector<ModuleBindings> bindings_;
};

}  // namespace lama::bytecode_translator::detail
