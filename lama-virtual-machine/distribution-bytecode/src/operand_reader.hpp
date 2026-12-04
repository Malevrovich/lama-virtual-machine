#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>

#include "binary_io/bytes.hpp"
#include "distribution_bytecode/operands.hpp"

namespace lama::distribution_bytecode::detail {

class OperandReader {
 public:
  OperandReader(std::span<const std::byte> code, std::size_t offset);

  std::size_t Position() const noexcept;

  [[noreturn]] void Fail(std::string_view reason) const;

  // Copies the native object representation; wire decoding and validation belong to Read().
  template <typename T>
    requires std::is_trivially_copyable_v<T>
  T ReadTrivial();

  template <typename T>
  T Read(std::string_view field);

 private:
  std::span<const std::byte> TakeBytes(std::size_t count);

  std::int32_t ReadInt();

  std::uint32_t ReadCount(std::string_view field);

  FunctionRef ReadFunction();

  GlobalRef ReadGlobal();

  static ExternalSymbol External(std::int32_t value);

  VariableRef ReadCapture();

  CaptureList ReadCaptures();

  std::span<const std::byte> code_;
  std::size_t position_;
  std::size_t start_;
};

template <typename T>
  requires std::is_trivially_copyable_v<T>
inline T OperandReader::ReadTrivial() {
  return binary_io::ReadNative<T>(TakeBytes(sizeof(T)));
}

template <typename T>
inline T OperandReader::Read(std::string_view field) {
  if constexpr (std::is_same_v<T, std::int32_t>) {
    return ReadInt();
  } else if constexpr (std::is_same_v<T, std::uint32_t>) {
    return ReadCount(field);
  } else if constexpr (std::is_same_v<T, StringRef>) {
    return {ReadCount("string offset")};
  } else if constexpr (std::is_same_v<T, CodeOffset>) {
    return {ReadCount("jump target")};
  } else if constexpr (std::is_same_v<T, FunctionRef>) {
    return ReadFunction();
  } else if constexpr (std::is_same_v<T, GlobalRef>) {
    return ReadGlobal();
  } else if constexpr (std::is_same_v<T, LocalSlot> || std::is_same_v<T, ArgumentSlot> ||
                       std::is_same_v<T, CaptureSlot>) {
    return {ReadCount("slot index")};
  } else if constexpr (std::is_same_v<T, CaptureList>) {
    return ReadCaptures();
  } else {
    static_assert(!std::is_same_v<T, T>, "unsupported file operand type");
  }
}

}  // namespace lama::distribution_bytecode::detail
