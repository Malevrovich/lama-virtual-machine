#pragma once

#include <cstddef>

#include "code/operations/impl/operation_catalog.hpp"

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
    struct LoadGlobal, struct StoreGlobal, struct LoadFrame, struct StoreFrame,

    struct Jump, struct JumpZero, struct JumpNonzero,

    impl::Extended,

    struct Eof
> {};
// clang-format on

inline constexpr std::size_t kOperationCount = Catalog::Size();

}  // namespace lama::code::core
