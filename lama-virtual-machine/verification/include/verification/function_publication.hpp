#pragma once

#include <span>

namespace lama::code {

class CodeStore;
class FunctionTable;
struct FunctionUpdate;

/// @brief Verifies a batch of functions, places their bytecode bodies and installs their targets.
/// Calls can refer to any function in the batch.
/// Code and function table must belong to the same program.
/// If placement fails, bodies appended before the error remain in the code store.
void PublishFunctions(CodeStore& code, FunctionTable& functions, std::span<const FunctionUpdate> updates);

}  // namespace lama::code
