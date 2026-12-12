#include "distribution_bytecode/impl/operand_reader.hpp"

#include <variant>

#include "binary_io/bytes.hpp"
#include "diagnostics/error.hpp"

namespace lama::distribution_bytecode::detail {

OperandReader::OperandReader(std::span<const std::byte> code, std::size_t offset) : code_(code), position_(offset) {
  if (offset >= code.size()) throw diagnostics::Error("instruction offset outside code section");
}

std::size_t OperandReader::Position() const noexcept { return position_; }

std::uint8_t OperandReader::ReadByte() { return std::to_integer<std::uint8_t>(TakeBytes(1).front()); }

std::span<const std::byte> OperandReader::TakeBytes(std::size_t count) {
  if (count > code_.size() - position_) throw diagnostics::Error("truncated operand");

  const auto bytes = code_.subspan(position_, count);
  position_ += count;
  return bytes;
}

std::int32_t OperandReader::ReadInt() {
  return binary_io::ReadLittleEndian<std::int32_t>(TakeBytes(sizeof(std::int32_t)));
}

std::uint32_t OperandReader::ReadCount(std::string_view field) {
  const auto value = ReadInt();
  if (value < 0) throw diagnostics::Error("negative {}: {}", field, value);
  return static_cast<std::uint32_t>(value);
}

FunctionRef OperandReader::ReadFunction() {
  const auto value = ReadInt();
  if (value < 0) return External(value);
  return CodeOffset{static_cast<std::uint32_t>(value)};
}

GlobalRef OperandReader::ReadGlobal() {
  const auto value = ReadInt();
  if (value < 0) return External(value);
  return GlobalSlot{static_cast<std::uint32_t>(value)};
}

ExternalSymbol OperandReader::External(std::int32_t value) {
  return {StringRef{static_cast<std::uint32_t>(-(value + 1))}};
}

VariableRef OperandReader::ReadCapture() {
  const auto kind = static_cast<VariableKind>(ReadByte());
  switch (kind) {
    case VariableKind::kGlobal:
      return std::visit([](auto ref) noexcept(noexcept(VariableRef(ref))) -> VariableRef { return ref; },
                        Read<GlobalRef>("global"));
    case VariableKind::kLocal:
      return Read<LocalSlot>("local");
    case VariableKind::kArgument:
      return Read<ArgumentSlot>("argument");
    case VariableKind::kCapture:
      return Read<CaptureSlot>("capture");
    default:
      throw diagnostics::Error("unknown capture kind {}", static_cast<std::uint8_t>(kind));
  }
}

CaptureList OperandReader::ReadCaptures() {
  const auto count = ReadCount("capture count");
  if (count > (code_.size() - position_) / 5) throw diagnostics::Error("truncated capture list");

  CaptureList captures;
  captures.reserve(count);
  for (std::uint32_t i = 0; i < count; ++i) captures.push_back(ReadCapture());
  return captures;
}

}  // namespace lama::distribution_bytecode::detail
