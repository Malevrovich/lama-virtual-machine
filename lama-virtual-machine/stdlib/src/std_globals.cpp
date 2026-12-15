#include "stdlib/std_globals.hpp"

#include "runtime/runtime_abi.hpp"

namespace lama::stdlib {
namespace {

constexpr runtime::NativeGlobal kStdGlobals[] = {
    {"sysargs", global_sysargs},
};

}  // namespace

std::span<const runtime::NativeGlobal> StdGlobals() noexcept { return kStdGlobals; }

}  // namespace lama::stdlib
