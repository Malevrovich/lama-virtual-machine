#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "code/identifiers.hpp"
#include "code/operations/operation.hpp"

namespace lama::execution {

namespace detail {
void BindCoreHandlers(OperationRegistry& registry) noexcept;
}  // namespace detail

/// @brief Append-only registry of internal operation descriptions and handlers.
///
/// Short and extended IDs are allocated independently. Mnemonics may repeat.
/// Handlers and descriptions occupy separate arrays indexed by the same ID, so dispatch
/// can read the handler table without accessing descriptions.
/// A code-building/execution context uses one registry; IDs from unrelated registries must not be mixed.
class OperationRegistry {
 public:
  /// @brief Installs the core operation descriptions. A VM binds their handlers when it constructs its registry.
  OperationRegistry();

  OperationRegistry(const OperationRegistry&) = delete;
  OperationRegistry& operator=(const OperationRegistry&) = delete;

  /// @brief Owns desc and returns a fresh @ref lama::execution::OpId.
  /// @throws std::invalid_argument For an empty mnemonic, null handler or inconsistent metadata.
  /// @throws std::length_error If the next ID would exceed @ref lama::execution::kMaxOpId.
  /// A failed registration leaves previous entries and the next ID unchanged.
  OpId Register(OperationDesc desc, OperationHandler handler);

  /// @brief Registers starting at @ref lama::execution::kFirstExtendedOpId, preserving short IDs.
  /// Shares the extended sequence with @ref lama::execution::OperationRegistry::Register once short IDs run out.
  /// Validation and failure guarantees are the same as for Register.
  OpId RegisterExtended(OperationDesc desc, OperationHandler handler);

  /// @brief Converts a numeric opcode to a registered operation ID.
  /// @throws std::out_of_range If opcode exceeds the encodable range or has not been registered.
  OpId Cast(std::uint32_t opcode) const;

  /// @brief Converts an opcode without checks when executing verified code.
  /// The caller guarantees that opcode is in range and registered in the execution registry.
  static constexpr OpId CastUnsafe(std::uint32_t opcode) noexcept { return OpId{opcode}; }

  /// @brief Returns the handler of a registered operation without checking the ID.
  /// Returns nullptr for a core operation until its handler has been bound.
  OperationHandler GetHandler(OpId id) const noexcept { return handlers_[id.Value()]; }

  /// @brief Returns the owned description of a registered ID without checks.
  /// The returned reference remains valid after further registrations.
  const OperationDesc& GetDescription(OpId id) const noexcept { return descriptions_[id.Value()]; }

  std::size_t Size() const noexcept;

 private:
  friend void detail::BindCoreHandlers(OperationRegistry& registry) noexcept;

  void BindCoreHandler(OpId id, OperationHandler handler) noexcept { handlers_[id.Value()] = handler; }

  OpId RegisterAt(std::uint32_t& next, OperationDesc desc, OperationHandler handler);

  std::vector<OperationHandler> handlers_;
  std::vector<OperationDesc> descriptions_;
  std::uint32_t next_short_{};
  std::uint32_t next_extended_{kFirstExtendedOpId};
  std::size_t size_{};
};

}  // namespace lama::execution
