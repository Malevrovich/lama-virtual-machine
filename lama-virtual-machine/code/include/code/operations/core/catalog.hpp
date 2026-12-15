#pragma once

#include <cstddef>

#include "code/operations/impl/operation_catalog.hpp"
#include "code/operations/operation.hpp"

namespace lama::code::core {

/// @brief Ordered built-in instructions: IDs before Extended use one-byte opcodes (0–254).
/// After Extended, IDs start at 255 and use the EXT prefix, taking two or three bytes per opcode.
/// The delimiter itself is not an instruction and receives no ID.
// clang-format off
struct Catalog : impl::OperationCatalog<
    struct Begin, struct Const, struct End, struct Call,
    struct Add, struct Sub, struct Mul, struct Div, struct Mod,
    struct Lt, struct Le, struct Gt, struct Ge, struct Eq, struct Ne,
    struct And, struct Or,
    struct Drop, struct Dup, struct Swap,
    struct LoadGlobal, struct StoreGlobal, struct LoadNativeGlobal, struct StoreNativeGlobal,
    struct LoadFrame, struct StoreFrame,

    struct Jump, struct JumpZero, struct JumpNonzero,

    struct String, struct StringSuffix, struct BuildArray, struct BuildSexp, struct Elem, struct Sta,
    struct Tag, struct Array, struct IsString, struct IsStrCmp, struct IsArray, struct IsSexp,
    struct IsBoxed, struct IsUnboxed, struct IsClosure, struct Fail, struct FailKeep,

    struct BeginClosure, struct Closure, struct CallClosure, struct LoadCapture, struct StoreCapture,

    impl::Extended,

    struct Eof
> {};
// clang-format on

template <typename Operation>
struct BinaryOperation : impl::CatalogEntry<Operation, Catalog> {
  static constexpr StackEffect stack{
      .required = {.fixed_count = 2}, .popped = {.fixed_count = 2}, .pushed = {.fixed_count = 1}};
};

inline constexpr std::size_t kOperationCount = Catalog::Size();

}  // namespace lama::code::core
