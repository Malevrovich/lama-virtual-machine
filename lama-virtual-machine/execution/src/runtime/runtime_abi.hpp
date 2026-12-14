#pragma once

#include <type_traits>

extern "C" {
#include <gc.h>
}

#include "execution/runtime/runtime_context.hpp"

static_assert(std::is_same_v<lama::execution::Value, aint>);
static_assert(sizeof(aint) == sizeof(void*));

extern "C" {
void* Bstring(aint* args);
void* Barray(aint* args, aint count);
aint LkindOf(void* object);
void* Belem(void* object, aint index);
void* Bsta(void* object, aint index, void* value);
aint Bstring_tag_patt(void* value);
aint Bstring_patt(void* value, void* pattern);
}
