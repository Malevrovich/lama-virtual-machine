#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>
#include <utility>
#include <variant>

#include <boost/pfr/core.hpp>
#include <boost/pfr/core_name.hpp>

#include "diagnostics/error.hpp"
#include "distribution_bytecode/impl/operand_reader.hpp"
#include "distribution_bytecode/instruction.hpp"

namespace lama::distribution_bytecode {

/// @brief Reads one file instruction at the given code-section byte offset.
///
/// The caller supplies an instruction start; the decoder does not establish boundaries
/// by scanning earlier bytes. All operands, including closure captures, must fit in the
/// supplied section. Local targets remain byte offsets. String references are checked
/// when looked up in @ref lama::bytecode_loader::StringTable, and code targets by the consumer.
/// An EOF instruction consumes one byte; checking that it is final belongs to the caller.
///
/// @throws lama::diagnostics::Error On an out-of-range start, unknown opcode, truncated operands,
/// invalid operand encoding, negative count or unknown capture kind. The error includes
/// the starting byte offset in its pending source position.
DecodedInstruction DecodeInstruction(std::span<const std::byte> code, std::size_t byte_offset);

/// @brief Reads one file instruction and returns the byte offset immediately after it.
///
/// The consumer must accept each concrete operation type as an rvalue. It is called exactly
/// once after all operands have been read. The operation exists for the duration of the call.
/// Offset and read errors follow the same rules as the overload returning
/// @ref lama::distribution_bytecode::DecodedInstruction. Consumer exceptions propagate unchanged.
template <typename Consumer>
std::size_t DecodeInstruction(std::span<const std::byte> code, std::size_t byte_offset, Consumer&& consume);

namespace detail {

template <InstructionOperation Op, typename Consumer>
void DecodeOperation(OperandReader& reader, Consumer&& consume) {
  Op operation{};
  boost::pfr::for_each_field(operation, [&](auto& field, auto index) {
    using Field = std::remove_cvref_t<decltype(field)>;
    field = reader.Read<Field>(boost::pfr::get_name<decltype(index)::value, Op>());
  });
  std::forward<Consumer>(consume)(std::move(operation));
}

template <typename Consumer, InstructionOperation... Ops>
consteval auto MakeDecoders(std::variant<Ops...>*) {
  using Decoder = void (*)(OperandReader&, Consumer&&);
  std::array<Decoder, 256> decoders{};
  const auto add = [&]<typename Op>() {
    auto& decoder = decoders[static_cast<std::uint8_t>(Op::opcode)];
    if (decoder) throw "duplicate file opcode";
    decoder = &DecodeOperation<Op, Consumer>;
  };
  (add.template operator()<Ops>(), ...);
  return decoders;
}

}  // namespace detail

template <typename Consumer>
std::size_t DecodeInstruction(std::span<const std::byte> code, std::size_t byte_offset, Consumer&& consume) {
  bool reading = true;
  auto deliver = [&](auto&& operation) {
    reading = false;
    std::forward<Consumer>(consume)(std::move(operation));
  };
  static constexpr auto kDecoders = detail::MakeDecoders<decltype(deliver)>(static_cast<Operation*>(nullptr));
  try {
    detail::OperandReader reader(code, byte_offset);
    const auto opcode = reader.ReadByte();
    const auto decode = kDecoders[opcode];
    if (!decode) throw diagnostics::Error("unknown opcode 0x{:02x}", opcode);
    decode(reader, std::move(deliver));
    return reader.Position();
  } catch (diagnostics::Error& error) {
    if (reading) error.RecordSite(diagnostics::DistributionSite{{byte_offset}});
    throw;
  }
}

}  // namespace lama::distribution_bytecode
