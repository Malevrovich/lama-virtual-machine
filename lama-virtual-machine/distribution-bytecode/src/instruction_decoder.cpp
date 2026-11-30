#include "distribution_bytecode/instruction_decoder.hpp"

#include <array>
#include <format>
#include <type_traits>
#include <utility>

#include <boost/pfr/core.hpp>
#include <boost/pfr/core_name.hpp>

#include "operand_reader.hpp"

namespace lama::distribution_bytecode {
namespace {

using detail::OperandReader;

template <InstructionOperation Op>
Operation ReadOperation(OperandReader& reader) {
  Op operation{};
  boost::pfr::for_each_field(operation, [&](auto& field, auto index) {
    using Field = std::remove_cvref_t<decltype(field)>;
    field = reader.Read<Field>(boost::pfr::get_name<decltype(index)::value, Op>());
  });
  return operation;
}

using Decoder = Operation (*)(OperandReader&);

template <InstructionOperation... Ops>
consteval auto MakeDecoders(std::variant<Ops...>*) {
  std::array<Decoder, 256> decoders{};
  const auto add = [&]<typename Op>() {
    auto& decoder = decoders[static_cast<std::uint8_t>(Op::opcode)];
    if (decoder) throw "duplicate file opcode";
    decoder = &ReadOperation<Op>;
  };
  (add.template operator()<Ops>(), ...);
  return decoders;
}

constexpr auto kDecoders = MakeDecoders(static_cast<Operation*>(nullptr));

}  // namespace

DecodedInstruction DecodeInstruction(std::span<const std::byte> code, std::size_t byte_offset) {
  OperandReader reader(code, byte_offset);
  const auto opcode = reader.ReadTrivial<std::uint8_t>();
  const auto decode = kDecoders[opcode];
  if (!decode) reader.Fail(std::format("unknown opcode 0x{:02x}", opcode));

  auto operation = decode(reader);
  return {byte_offset, reader.Position(), std::move(operation)};
}

}  // namespace lama::distribution_bytecode
