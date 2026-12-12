#include "execution/runtime/runtime_context.hpp"

#include "diagnostics/error.hpp"
#include "runtime/runtime_abi.hpp"

namespace lama::execution {
namespace {

RuntimeContext* owner = nullptr;

}  // namespace

RuntimeContext::~RuntimeContext() {
  if (initialized_) {
    __shutdown();
    owner = nullptr;
  }
}

void RuntimeContext::Initialize() {
  if (initialized_) return;
  if (owner != nullptr) throw diagnostics::Error("Lama runtime is owned by another VM");
  __init();
  owner = this;
  initialized_ = true;
}

}  // namespace lama::execution
