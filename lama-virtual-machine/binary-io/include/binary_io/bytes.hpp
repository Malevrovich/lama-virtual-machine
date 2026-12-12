#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <span>
#include <type_traits>

#include "diagnostics/error.hpp"

namespace lama::binary_io {

/// @brief Reads a native representation of any trivially copyable T without checking the buffer size.
template <typename T>
  requires std::is_trivially_copyable_v<T>
T ReadNativeUnsafe(const std::byte* source) noexcept;

/// @brief Reads a native representation of any trivially copyable T, checking the buffer size.
template <typename T>
  requires std::is_trivially_copyable_v<T>
T ReadNative(std::span<const std::byte> source);

/// @brief Writes a native representation of any trivially copyable T, checking the buffer size.
template <typename T>
  requires std::is_trivially_copyable_v<T>
void WriteNative(std::span<std::byte> destination, const T& value);

/// @brief Reads a signed or unsigned little-endian integer, checking the buffer size.
template <typename T>
  requires(std::integral<T> && !std::same_as<T, bool>)
T ReadLittleEndian(std::span<const std::byte> source);

/// @brief Writes a little-endian integer, optionally copying only its least significant bytes.
template <typename T>
  requires(std::integral<T> && !std::same_as<T, bool>)
void WriteLittleEndian(std::span<std::byte> destination, T value, std::size_t byte_count = sizeof(T));

namespace detail {

inline void CheckSize(std::size_t available, std::size_t required) {
  if (available < required) throw diagnostics::Error("binary buffer is too small");
}

template <std::size_t Size>
void ConvertByteOrder(std::array<std::byte, Size>& bytes) noexcept {
  if constexpr (std::endian::native == std::endian::big) {
    std::reverse(bytes.begin(), bytes.end());
  }
}

}  // namespace detail

template <typename T>
  requires std::is_trivially_copyable_v<T>
T ReadNativeUnsafe(const std::byte* source) noexcept {
  std::array<std::byte, sizeof(T)> bytes;
  std::memcpy(bytes.data(), source, sizeof(T));
  return std::bit_cast<T>(bytes);
}

template <typename T>
  requires std::is_trivially_copyable_v<T>
T ReadNative(std::span<const std::byte> source) {
  detail::CheckSize(source.size(), sizeof(T));
  return ReadNativeUnsafe<T>(source.data());
}

template <typename T>
  requires std::is_trivially_copyable_v<T>
void WriteNative(std::span<std::byte> destination, const T& value) {
  detail::CheckSize(destination.size(), sizeof(T));

  const auto bytes = std::bit_cast<std::array<std::byte, sizeof(T)>>(value);
  std::memcpy(destination.data(), bytes.data(), bytes.size());
}

template <typename T>
  requires(std::integral<T> && !std::same_as<T, bool>)
T ReadLittleEndian(std::span<const std::byte> source) {
  auto bytes = ReadNative<std::array<std::byte, sizeof(T)>>(source);
  detail::ConvertByteOrder(bytes);
  return std::bit_cast<T>(bytes);
}

template <typename T>
  requires(std::integral<T> && !std::same_as<T, bool>)
void WriteLittleEndian(std::span<std::byte> destination, T value, std::size_t byte_count) {
  if (byte_count > sizeof(T)) throw diagnostics::Error("integer byte count exceeds its size");
  detail::CheckSize(destination.size(), byte_count);

  auto bytes = std::bit_cast<std::array<std::byte, sizeof(T)>>(value);
  detail::ConvertByteOrder(bytes);
  if (byte_count != 0) std::memcpy(destination.data(), bytes.data(), byte_count);
}

}  // namespace lama::binary_io
