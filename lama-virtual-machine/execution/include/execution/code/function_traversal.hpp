#pragma once

#include <cstdint>
#include <functional>
#include <span>
#include <vector>

#include "execution/identifiers.hpp"

namespace lama::execution {

class CodeStore;
class FunctionTable;
struct FunctionCode;

/// @brief Walks unmarked functions reachable through core CALL from start, using caller-owned marks.
/// A nonzero visited slot skips that target and its outgoing edges. Native targets are marked leaves without a visit.
/// Calls visit after resolving all CALL targets in that body, allowing unchecked target access by the visitor.
/// Marks functions when queued, handling cycles; rolls back only this call's new marks on failure.
/// visited must cover all registered functions. The visitor must not modify marks, code or tables.
/// @return Newly marked function IDs. Does not verify arities or stack state.
/// @throws std::out_of_range For an unknown start function.
/// @throws std::logic_error For an unpublished start or an undersized marks span.
/// @throws std::runtime_error With the referring function, IP and source position for an unknown/unpublished CALL
/// target. Exceptions from visit propagate unchanged.
std::vector<FunctionId> WalkReachableFunctions(const CodeStore& code, const FunctionTable& functions, FunctionId start,
                                               std::span<std::uint8_t> visited,
                                               const std::function<void(const FunctionCode&)>& visit);

}  // namespace lama::execution
