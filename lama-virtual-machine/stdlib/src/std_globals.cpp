#include "stdlib/std_globals.hpp"

#include "code/values/runtime_abi.hpp"

namespace lama::stdlib {
namespace {

constexpr code::NativeGlobal kStdGlobals[] = {
    {"sysargs", global_sysargs},
};

}  // namespace

std::span<const code::NativeGlobal> StdGlobals() noexcept { return kStdGlobals; }

}  // namespace lama::stdlib
