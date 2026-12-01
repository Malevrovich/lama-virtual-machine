#include "execution/value.hpp"

#include <cstdint>
#include <limits>
#include <runtime_common.h>
#include <stdexcept>
#include <type_traits>

#include <gtest/gtest.h>

namespace lama::execution {
namespace {

static_assert(std::is_same_v<Value, aint>);
static_assert(sizeof(Value) == sizeof(void*));

TEST(LamaValue, UsesRuntimeIntegerRepresentation) {
  EXPECT_EQ(BoxInteger(0), 1);
  EXPECT_EQ(BoxInteger(42), 85);
  EXPECT_EQ(BoxInteger(-1), -1);
  EXPECT_EQ(BoxInteger(std::numeric_limits<std::int32_t>::min()), -4294967295LL);
  EXPECT_EQ(BoxInteger(std::numeric_limits<std::int32_t>::max()), 4294967295LL);
  for (const Value integer : {0, 42, -1, -128, 127}) {
    EXPECT_EQ(BoxInteger(integer), BOX(integer));
    EXPECT_EQ(UnboxInteger(BoxInteger(integer)), integer);
  }
  EXPECT_TRUE(IsInteger(-1));
  EXPECT_FALSE(IsInteger(0));
  EXPECT_FALSE(IsInteger(8));
  EXPECT_THROW(UnboxInteger(8), std::invalid_argument);

  const auto min = std::numeric_limits<Value>::min() / 2;
  const auto max = std::numeric_limits<Value>::max() / 2;
  EXPECT_EQ(BoxInteger(min), std::numeric_limits<Value>::min() + 1);
  EXPECT_EQ(BoxInteger(max), std::numeric_limits<Value>::max());
  EXPECT_EQ(UnboxInteger(std::numeric_limits<Value>::min() + 1), min);
  EXPECT_EQ(UnboxInteger(std::numeric_limits<Value>::max()), max);
  EXPECT_THROW(BoxInteger(min - 1), std::out_of_range);
  EXPECT_THROW(BoxInteger(max + 1), std::out_of_range);
}

}  // namespace
}  // namespace lama::execution
