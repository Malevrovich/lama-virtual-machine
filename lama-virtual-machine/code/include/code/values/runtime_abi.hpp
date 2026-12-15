#pragma once

#include <regex.h>
#include <type_traits>

extern "C" {
#include <gc.h>
}

#include "code/values/value.hpp"

static_assert(std::is_same_v<lama::execution::Value, aint>);
static_assert(sizeof(aint) == sizeof(void*));

extern "C" {
extern void* global_sysargs;
void set_args(aint argc, char* argv[]);

aint LtagHash(const char* name);
aint Lwrite(aint value);
aint Lread();
aint Llength(void* object);
void* Lstring(aint* args);
void* Lstringcat(aint* args);
void* Lsubstring(aint* args);
aint LmatchSubString(char* subject, char* pattern, aint position);
regex_t* Lregexp(char* pattern);
aint LregexpMatch(regex_t* pattern, char* subject, aint position);
void Bprintf(char* format, ...);
void* Bsprintf(char* format, ...);
[[noreturn]] void failure(char* format, ...);

void* LmakeArray(aint length);
aint Lcompare(void* left, void* right);
aint LflatCompare(void* left, void* right);
aint LcompareTags(void* left, void* right);
aint Lhash(void* value);
void* LmakeString(aint length);
aint Lrandom(aint bound);
void* Lclone(aint* args);
aint Ls__Infix_43(void* left, void* right);
void* Ls__Infix_58(void** args);
void* Li__Infix_4343(aint* args);
void* Lfst(void* pair);
void* Lsnd(void* pair);
void* Bstring(aint* args);
void* Bclosure(aint* args, aint count);
void* Barray(aint* args, aint count);
void* Bsexp(aint* args, aint count);
aint LkindOf(void* object);
void* Belem(void* object, aint index);
void* Bsta(void* object, aint index, void* value);
aint Bstring_tag_patt(void* value);
aint Bstring_patt(void* value, void* pattern);
aint Btag(void* value, aint tag, aint field_count);
aint Barray_patt(void* value, aint length);
aint Barray_tag_patt(void* value);
aint Bsexp_tag_patt(void* value);
aint Bboxed_patt(void* value);
aint Bunboxed_patt(void* value);
aint Bclosure_tag_patt(void* value);
void Bmatch_failure(void* value, const char* module, aint line, aint column);
}
