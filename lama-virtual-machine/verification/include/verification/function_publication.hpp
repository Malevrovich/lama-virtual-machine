#pragma once

#include <span>

#include "code/program_context.hpp"

namespace lama::code {

struct FunctionUpdate;

/// @brief Verifies a batch of functions, places their bytecode bodies and installs their targets.
/// Calls can refer to any function in the batch.
/// If placement fails, bodies appended before the error remain in the code store.
void PublishFunctions(ProgramContext context, std::span<const FunctionUpdate> updates);

}  // namespace lama::code
