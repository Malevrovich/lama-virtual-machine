#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "execution/identifiers.hpp"

namespace lama::execution {

class OperationRegistry;
class CodeStore;
class FunctionTable;

/// @brief Verifies the structure of a complete internal function before placement.
///
/// Checks:
/// - the body is nonempty and begins with BEGIN;
/// - every opcode is complete, fits the supported EXT encoding and names a registered operation;
/// - all operands occupy their full declared widths within the body;
/// - BEGIN occurs only at entry and the host-only EOF is absent;
/// - exactly one END is present, at an instruction boundary at the end of the body.
///
/// Does not check stack effects/depth, operand values, call targets/arities or control-flow targets.
/// Label binding and target boundaries are checked by @ref lama::execution::FunctionBuilder::Finalize.
/// @throws std::invalid_argument With the owner and body offset if verification fails.
void VerifyFunctionBodyStructure(std::span<const std::byte> code, const OperationRegistry& operations,
                                 FunctionId owner);

/// @brief Ensures every reachable core CALL target exists, resolves to executable code and has matching arity.
/// Uses verified as traversal marks, skipping targets already verified; failures clear all marks.
void VerifyFunctionCalls(const CodeStore& code, const FunctionTable& functions, FunctionId start,
                         std::span<std::uint8_t> verified);

}  // namespace lama::execution
