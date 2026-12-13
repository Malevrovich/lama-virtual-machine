#pragma once

#include <cstddef>
#include <type_traits>

#include <runtime_common.h>

#include "execution/runtime/runtime_context.hpp"

static_assert(std::is_same_v<lama::execution::Value, aint>);
static_assert(sizeof(aint) == sizeof(void*));

extern "C" {
void __init();
void __shutdown();
void* Bstring(aint* args);
void* Belem(void* object, aint index);
void* Bsta(void* object, aint index, void* value);
aint Bstring_tag_patt(void* value);
aint Bstring_patt(void* value, void* pattern);
}
