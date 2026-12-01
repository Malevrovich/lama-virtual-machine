#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "execution/identifiers.hpp"
#include "execution/operations/operation.hpp"

namespace lama::execution {

/**
 * @brief Append-only registry of internal operation descriptions and handlers.
 *
 * The registry starts empty. Built-in and specialized operations use the same API.
 * IDs are consecutive from zero and keep their meaning for this registry's lifetime;
 * there is no removal or replacement. Names need not be unique: identity is the ID.
 * Handlers and descriptions occupy separate arrays indexed by the same ID, so dispatch
 * can read the handler table without accessing descriptions.
 */
class OperationRegistry {
 public:
  /**
   * @brief Owns desc and returns a fresh @ref lama::execution::OpId.
   * @throws std::invalid_argument For an empty mnemonic, null handler or inconsistent metadata.
   * @throws std::length_error If the next ID would exceed @ref lama::execution::kMaxOpId.
   * A failed registration leaves previous entries and the next ID unchanged.
   */
  OpId Register(OperationDesc desc, OperationHandler handler);

  /**
   * @brief Returns a handler by value without accessing the description array.
   * @throws std::out_of_range With the numeric OpId if it is unknown.
   * The returned pointer remains valid after further registrations.
   */
  OperationHandler GetHandler(OpId id) const {
    if (id.value >= handlers_.size()) [[unlikely]] {
      throw std::out_of_range("unknown OpId " + std::to_string(id.value));
    }
    return GetHandlerUnsafe(id);
  }

  /**
   * @brief Returns a handler without checking the ID, for dispatch of validated code.
   * @pre id identifies an operation registered in this registry.
   * An unknown ID causes undefined behavior. Like @ref lama::execution::OperationRegistry::GetHandler,
   * the returned pointer remains valid after further registrations.
   */
  OperationHandler GetHandlerUnsafe(OpId id) const noexcept { return handlers_[id.value]; }

  /**
   * @brief Looks up an owned description, checking that its ID has been registered.
   * @throws std::out_of_range With the numeric OpId if it is unknown.
   * The returned reference may be invalidated by @ref lama::execution::OperationRegistry::Register;
   * retain the ID and look up again after registration.
   */
  const OperationDesc& GetDescription(OpId id) const;

  std::size_t Size() const noexcept;

 private:
  std::vector<OperationHandler> handlers_;
  std::vector<OperationDesc> descriptions_;
};

}  // namespace lama::execution
