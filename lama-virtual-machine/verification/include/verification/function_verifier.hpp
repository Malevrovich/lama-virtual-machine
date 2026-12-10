#pragma once

#include <span>

namespace lama::code {

class CodeStore;
class FunctionTable;
struct FunctionUpdate;

/// @brief Verifies candidates and their direct calls against the batch and already published targets.
void VerifyFunctionUpdates(const CodeStore& code, const FunctionTable& functions,
                           std::span<const FunctionUpdate> updates);

}  // namespace lama::code
