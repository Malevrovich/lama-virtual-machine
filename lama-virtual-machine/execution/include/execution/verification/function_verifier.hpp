#pragma once

#include <cstddef>
#include <span>

#include "execution/identifiers.hpp"

namespace lama::execution {

class OperationRegistry;

/// @brief Verifies the structure of a complete internal function before placement.
///
/// Requires BEGIN at entry, no later BEGIN, complete registered instructions and a single END at the end.
/// Labels are checked by @ref lama::execution::FunctionBuilder::Finalize.
/// @throws std::invalid_argument With the owner and body offset if verification fails.
void VerifyFunctionBody(std::span<const std::byte> code, const OperationRegistry& operations, FunctionId owner);

}  // namespace lama::execution
