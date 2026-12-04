#pragma once

#include "execution/identifiers.hpp"

namespace lama::execution {

class FunctionTable;

/// @brief Registers Lama's write(value) adapter and returns its stable function ID.
FunctionId RegisterWrite(FunctionTable& functions);

}  // namespace lama::execution
