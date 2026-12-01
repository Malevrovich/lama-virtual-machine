#include "code/instruction_encoding.hpp"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

namespace lama::execution {
namespace {

OpId Read(std::initializer_list<std::uint8_t> bytes) {
  std::vector<std::byte> code;
  for (const auto byte : bytes) code.push_back(static_cast<std::byte>(byte));
  std::size_t cursor = 0;
  const auto operation = detail::ReadOpcode(code, cursor);
  EXPECT_EQ(cursor, code.size());
  std::size_t trusted_cursor = 0;
  EXPECT_EQ(detail::DecodeOpcode([&]() { return std::to_integer<std::uint32_t>(code[trusted_cursor++]); }), operation);
  EXPECT_EQ(trusted_cursor, code.size());
  return operation;
}

TEST(OpcodeDecoding, ReadsIndependentShortAndExtendedByteSamples) {
  EXPECT_EQ(Read({0}), OpId{0});
  EXPECT_EQ(Read({254}), OpId{254});
  EXPECT_EQ(Read({255, 0}), OpId{255});
  EXPECT_EQ(Read({255, 1}), OpId{256});
  EXPECT_EQ(Read({255, 127}), OpId{382});
  EXPECT_EQ(Read({255, 128, 1}), OpId{383});
  EXPECT_EQ(Read({255, 255, 127}), OpId{16638});
}

TEST(OpcodeDecoding, RejectsTruncatedAndOverflowingExtensions) {
  EXPECT_THROW(Read({}), std::out_of_range);
  EXPECT_THROW(Read({255}), std::out_of_range);
  EXPECT_THROW(Read({255, 128}), std::out_of_range);
  EXPECT_THROW(Read({255, 128, 128}), std::out_of_range);
  EXPECT_THROW(Read({255, 128, 128, 1}), std::out_of_range);
  EXPECT_THROW(Read({255, 128, 128, 128, 128, 128, 0}), std::out_of_range);
  EXPECT_THROW(Read({255, 128, 128, 128, 128, 16}), std::out_of_range);
  EXPECT_THROW(Read({255, 129, 254, 255, 255, 15}), std::out_of_range);

  const std::byte overflow[]{std::byte{255}, std::byte{128}, std::byte{128}};
  std::size_t cursor = 0;
  EXPECT_THROW(detail::DecodeOpcode([&]() { return std::to_integer<std::uint32_t>(overflow[cursor++]); }),
               std::out_of_range);
  EXPECT_EQ(cursor, 3);
}

TEST(OpcodeEncoding, RejectsOverflowBeforeWritingBytes) {
  std::byte bytes[]{std::byte{0xaa}, std::byte{0xbb}, std::byte{0xcc}};
  std::size_t cursor = 0;
  EXPECT_THROW(detail::OpcodeSize(OpId{16639}), std::out_of_range);
  EXPECT_THROW(detail::WriteOpcode(bytes, cursor, OpId{16639}), std::out_of_range);
  EXPECT_EQ(cursor, 0);
  EXPECT_EQ(bytes[0], std::byte{0xaa});
  EXPECT_EQ(bytes[1], std::byte{0xbb});
  EXPECT_EQ(bytes[2], std::byte{0xcc});
}

}  // namespace
}  // namespace lama::execution
