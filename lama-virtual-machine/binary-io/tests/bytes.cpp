#include "binary_io/bytes.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include <gtest/gtest.h>

namespace lama::binary_io {
namespace {

TEST(BinaryBytesSmoke, ReadsAndWritesLittleEndianInteger) {
  const std::array<std::byte, 4> expected{std::byte{0x78}, std::byte{0x56}, std::byte{0x34}, std::byte{0x12}};
  EXPECT_EQ(ReadLittleEndian<std::uint32_t>(expected), 0x12345678u);
  std::array<std::byte, 4> written{};
  WriteLittleEndian(written, std::uint32_t{0x12345678});
  EXPECT_EQ(written, expected);
}

TEST(BinaryBytesSmoke, ReadsAndWritesNativeValue) {
  const double value = 1.5;
  std::array<std::byte, sizeof(value)> bytes{};
  WriteNative(bytes, value);
  EXPECT_EQ(ReadNative<double>(bytes), value);
}

}  // namespace
}  // namespace lama::binary_io
