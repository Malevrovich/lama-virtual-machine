#pragma once

#include <span>
#include <string_view>

#include "execution/code/native_function.hpp"
#include "execution/identifiers.hpp"

namespace lama::execution {

class FunctionTable;

/// @brief A public Std name and its VM adapter with fixed arity.
struct StdFunction {
  std::string_view name;
  NativeFunction target;
};

/// @brief Native functions provided by the Std import for this VM.
std::span<const StdFunction> StdFunctions() noexcept;

/// @brief Registers one native Std function by its public name and returns its ID.
/// @throws std::invalid_argument If the name is absent from @ref lama::execution::StdFunctions.
FunctionId RegisterStdFunction(FunctionTable& functions, std::string_view name);

}  // namespace lama::execution
