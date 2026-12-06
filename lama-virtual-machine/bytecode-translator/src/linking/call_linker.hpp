#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "bytecode_translator/prepare_modules.hpp"
#include "distribution_bytecode/operands.hpp"

namespace lama::execution {
class FunctionTable;
}

namespace lama::bytecode_translator::detail {

class CallLinker {
 public:
  struct ReferenceSite {
    std::uint32_t offset;
    std::optional<std::uint32_t> line;
    std::string_view mnemonic;
  };

  CallLinker(execution::FunctionTable& functions, std::span<const NamedBytecodeModule> modules);

  execution::FunctionId FunctionAt(std::size_t module, std::uint32_t offset);
  execution::FunctionId ResolveFunction(std::size_t module, const distribution_bytecode::FunctionRef& target,
                                        ReferenceSite site);

  void VerifyTargets(std::size_t module) const;

 private:
  using Names = std::map<std::string_view, execution::FunctionId>;
  using Exports = std::map<std::string_view, Names>;

  struct Target {
    execution::FunctionId id;
    std::optional<std::string_view> export_name;
    std::optional<ReferenceSite> first_reference;
  };

  struct ModuleBindings {
    std::map<std::uint32_t, Target> targets;
    Names visible_names;
  };

  Exports BuildExports();
  Names RegisterExports(std::size_t module);
  Names RegisterStd();
  void ImportFunctions(std::size_t module, const Exports& exports);

  Target& ReserveTarget(std::size_t module, std::uint32_t offset);

  execution::FunctionTable& functions_;
  std::span<const NamedBytecodeModule> modules_;
  std::vector<ModuleBindings> bindings_;
};

}  // namespace lama::bytecode_translator::detail
