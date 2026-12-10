#include "code/operations/core_operations.hpp"

#include "code/operations/operation_registry.hpp"

namespace lama::code {

void detail::BindCoreHandlers(OperationRegistry& registry) noexcept {
  core::Catalog::ForEach(
      [&registry]<typename Operation>(Operation) { registry.BindCoreHandler(Operation::id, &Operation::Execute); });
}

}  // namespace lama::code
