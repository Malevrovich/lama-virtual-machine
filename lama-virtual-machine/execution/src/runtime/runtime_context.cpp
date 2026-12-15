#include "execution/runtime/runtime_context.hpp"

#include "code/values/runtime_abi.hpp"
#include "diagnostics/error.hpp"

namespace lama::execution {
namespace {

RuntimeContext* owner = nullptr;

}  // namespace

RuntimeContext::~RuntimeContext() {
  if (owner == this) {
    __shutdown();
    owner = nullptr;
  }
}

void RuntimeContext::Initialize(std::span<Value> roots) {
  if (owner == this) return PublishRoots(roots);
  if (owner != nullptr) throw diagnostics::Error("Lama runtime is owned by another VM");
  __init();
  owner = this;

  // set_args can trigger collection while building the argument array.
  PublishRoots(roots);
  set_args(static_cast<aint>(arguments_.size()), arguments_.data());
  arguments_ = {};
}

}  // namespace lama::execution
