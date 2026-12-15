#pragma once

#include <span>

#include "code/program_context.hpp"

namespace lama::code {

struct FunctionUpdate;

/// @brief Verifies the batch, then consumes bytecode bodies to install their targets.
/// Calls can refer to any function in the batch. Successful placement leaves each body empty.
/// @throws lama::diagnostics::Error If verification fails or the code or version limit would be exceeded.
void PublishFunctions(ProgramContext context, std::span<FunctionUpdate> updates);

}  // namespace lama::code
