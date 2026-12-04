#pragma once

#include <cstddef>
#include <runtime_common.h>
#include <type_traits>

#include "execution/runtime/runtime_context.hpp"

static_assert(std::is_same_v<lama::execution::Value, aint>);
static_assert(sizeof(aint) == sizeof(void*));

extern "C" {
void __init();
void __shutdown();
aint Lwrite(aint value);
}
