#pragma once

#include <span>

#include "code/program_context.hpp"

namespace lama::code {

struct FunctionUpdate;

/// @brief Verifies instruction bodies, variable slots, closures and direct calls before publication.
/// Uses scratch storage in @ref lama::code::FunctionTable. Checks on the same table must not overlap.
void VerifyFunctionUpdates(ProgramContext context, std::span<const FunctionUpdate> updates);

}  // namespace lama::code
