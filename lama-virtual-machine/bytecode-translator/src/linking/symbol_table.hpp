#pragma once

#include <cstdint>
#include <map>
#include <string_view>
#include <variant>

#include "code/identifiers.hpp"
#include "diagnostics/error.hpp"

namespace lama::bytecode_translator::detail {

/// @brief An absolute VM slot or a cell in the runtime's global table.
using GlobalTarget = std::variant<std::uint32_t, code::NativeGlobalId>;

/// @brief Exports or visible names of one module. Names are borrowed for the duration of linking.
class SymbolTable {
 public:
  void AddFunction(std::string_view name, code::FunctionId id) { functions_.try_emplace(name, id); }
  void AddGlobal(std::string_view name, GlobalTarget target) { globals_.try_emplace(name, target); }

  void Import(const SymbolTable& exports);
  code::FunctionId ResolveFunction(std::string_view name) const;
  GlobalTarget ResolveGlobal(std::string_view name) const;

 private:
  std::map<std::string_view, code::FunctionId> functions_;
  std::map<std::string_view, GlobalTarget> globals_;
};

inline void SymbolTable::Import(const SymbolTable& exports) {
  functions_.insert(exports.functions_.begin(), exports.functions_.end());
  globals_.insert(exports.globals_.begin(), exports.globals_.end());
}

inline code::FunctionId SymbolTable::ResolveFunction(std::string_view name) const {
  auto found = functions_.find(name);
  if (found == functions_.end()) throw diagnostics::Error("unknown external function '{}'", name);
  return found->second;
}

inline GlobalTarget SymbolTable::ResolveGlobal(std::string_view name) const {
  auto found = globals_.find(name);
  if (found == globals_.end()) throw diagnostics::Error("unknown external global '{}'", name);
  return found->second;
}

}  // namespace lama::bytecode_translator::detail
