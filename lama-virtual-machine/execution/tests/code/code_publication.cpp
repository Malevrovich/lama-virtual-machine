#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

#include "execution/code/code_store.hpp"
#include "execution/code/function_body.hpp"
#include "execution/code/function_table.hpp"
#include "execution/operations/core_operations.hpp"
#include "execution/operations/operation_registry.hpp"

namespace lama::execution {
namespace {

void Execute(Vm&, OpId) {}

OpId Register(OperationRegistry& registry, std::initializer_list<OperandKind> operands = {}) {
  return registry.Register({.mnemonic = "TEST", .operands = operands}, Execute);
}

template <typename Code>
std::vector<std::uint8_t> Bytes(const Code& code) {
  std::vector<std::uint8_t> result;
  for (const auto byte : code.Bytes()) result.push_back(std::to_integer<std::uint8_t>(byte));
  return result;
}

TEST(FunctionBody, RejectsInvalidOperands) {
  OperationRegistry registry;
  FunctionBody body(registry, FunctionId{0});
  struct Range {
    OperandKind kind;
    std::int64_t min;
    std::int64_t max;
  };
  const Range ranges[] = {
      {OperandKind::kI8, -128, 127},
      {OperandKind::kU8, 0, 255},
      {OperandKind::kI32, std::numeric_limits<std::int32_t>::min(), std::numeric_limits<std::int32_t>::max()},
      {OperandKind::kU32, 0, std::numeric_limits<std::uint32_t>::max()},
  };
  for (const auto& range : ranges) {
    SCOPED_TRACE(static_cast<int>(range.kind));
    const auto operation = Register(registry, {range.kind});
    body.Emit(operation, range.min);
    body.Emit(operation, range.max);
    EXPECT_THROW(body.Emit(operation, range.min - 1), std::invalid_argument);
    EXPECT_THROW(body.Emit(operation, range.max + 1), std::invalid_argument);
  }

  const auto call = Register(registry, {OperandKind::kFunctionId, OperandKind::kU32});
  EXPECT_THROW(body.Emit(call), std::invalid_argument);
  EXPECT_THROW(body.Emit(call, FunctionId{0}, 1, 2), std::invalid_argument);
  EXPECT_THROW(body.Emit(call, 0, 1), std::invalid_argument);
  EXPECT_THROW(body.Emit(OpId{0}, FunctionId{0}), std::invalid_argument);
  const auto label = body.NewLabel();
  EXPECT_THROW(body.Emit(OpId{0}, label), std::invalid_argument);
  EXPECT_THROW(body.Emit(OpId{3}, std::numeric_limits<std::uint64_t>::max()), std::invalid_argument);
  EXPECT_THROW(body.Emit(OpId{100}), std::out_of_range);
}

TEST(FunctionBody, EncodesShortAndExtendedOpcodes) {
  OperationRegistry registry;
  for (std::uint32_t index = 0; index <= 16638; ++index) Register(registry);
  EXPECT_THROW(Register(registry), std::length_error);
  EXPECT_EQ(registry.Size(), 16639);
  FunctionBody body(registry, FunctionId{0});
  for (const std::uint32_t id : {0, 254, 255, 256, 382, 383, 16638}) body.Emit(OpId{id});

  EXPECT_EQ(Bytes(body), (std::vector<std::uint8_t>{0x00, 0xfe, 0xff, 0x00, 0xff, 0x01, 0xff, 0x7f, 0xff, 0x80, 0x01,
                                                    0xff, 0xff, 0x7f}));
}

TEST(FunctionBody, EncodesNativeOperandWidthsAndOrder) {
  OperationRegistry registry;
  const auto operation = Register(registry, {OperandKind::kI8, OperandKind::kI32, OperandKind::kU8, OperandKind::kU32,
                                             OperandKind::kFunctionId, OperandKind::kCodeIndex});
  FunctionBody body(registry, FunctionId{0});
  const auto start = body.NewLabel();
  body.Bind(start);
  body.Emit(operation, -128, -2147483648LL, 255, 0x12345678, FunctionId{0x89abcdef}, start);
  body.Finalize();

  // Independent native byte sample for the project's Linux x86_64 target, including an unaligned i32.
  EXPECT_EQ(Bytes(body), (std::vector<std::uint8_t>{0, 0x80, 0, 0, 0, 0x80, 0xff, 0x78, 0x56, 0x34, 0x12, 0xef, 0xcd,
                                                    0xab, 0x89, 0, 0, 0, 0}));
}

TEST(CodeStore, RejectsOversizedAppendWithoutChangingEarlierCode) {
  OperationRegistry registry;
  RegisterCoreOperations(registry);
  FunctionBody body(registry, FunctionId{0});
  body.Emit(core::kBegin, 0, 0);
  body.Emit(core::kConst, 1);
  body.Emit(core::kEnd);
  body.Finalize();
  CodeStore store(30);
  store.Append(body);
  const auto* address = store.Bytes().data();

  FunctionBody second(registry, FunctionId{1});
  second.Emit(core::kBegin, 0, 0);
  second.Emit(Register(registry));
  second.Emit(core::kConst, 42);
  second.Emit(core::kEnd);
  second.Finalize();
  EXPECT_THROW(store.Append(second), std::length_error);
  EXPECT_EQ(Bytes(store), Bytes(body));

  EXPECT_EQ(store.Append(body), CodeIndex{15});
  EXPECT_EQ(store.Size(), store.Capacity());
  EXPECT_EQ(store.Bytes().data(), address);
  const auto body_bytes = Bytes(body);
  auto expected = body_bytes;
  expected.insert(expected.end(), body_bytes.begin(), body_bytes.end());
  EXPECT_EQ(Bytes(store), expected);
}

TEST(CodeStore, RebasesForwardAndBackwardTargetsForEachPlacement) {
  OperationRegistry registry;
  RegisterCoreOperations(registry);
  const auto nop = Register(registry);
  const auto jump = Register(registry, {OperandKind::kCodeIndex});
  while (registry.Size() < 256) Register(registry);
  const auto extended = Register(registry, {OperandKind::kI8});
  CodeStore store(128);
  FunctionBody prefix(registry, FunctionId{0});
  prefix.Emit(core::kBegin, 0, 0);
  prefix.Emit(core::kConst, 1);
  prefix.Emit(core::kEnd);
  prefix.Finalize();
  store.Append(prefix);

  FunctionBody body(registry, FunctionId{1});
  body.Emit(core::kBegin, 0, 0);
  const auto start = body.NewLabel();
  const auto finish = body.NewLabel();
  body.Bind(start);
  body.Emit(extended, 7);
  body.Emit(jump, finish);
  body.Emit(nop);
  body.Bind(finish);
  body.Emit(jump, start);
  body.Emit(core::kEnd);
  body.Finalize();
  EXPECT_EQ(Bytes(body),
            (std::vector<std::uint8_t>{0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 1, 7, 4, 18, 0, 0, 0, 3, 4, 9, 0, 0, 0, 2}));

  EXPECT_EQ(store.Append(body), CodeIndex{15});
  EXPECT_EQ(store.Append(body), CodeIndex{39});
  auto expected = Bytes(prefix);
  const std::uint8_t first[]{0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 1, 7, 4, 33, 0, 0, 0, 3, 4, 24, 0, 0, 0, 2};
  const std::uint8_t second[]{0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 1, 7, 4, 57, 0, 0, 0, 3, 4, 48, 0, 0, 0, 2};
  expected.insert(expected.end(), std::begin(first), std::end(first));
  expected.insert(expected.end(), std::begin(second), std::end(second));
  EXPECT_EQ(Bytes(store), expected);
}

TEST(FunctionBody, ResolvesLabelsOnlyAfterAllTargetsAreValid) {
  OperationRegistry registry;
  const auto nop = Register(registry);
  const auto jump = Register(registry, {OperandKind::kCodeIndex});
  FunctionBody body(registry, FunctionId{0});
  const auto first = body.NewLabel();
  const auto second = body.NewLabel();
  EXPECT_THROW(body.Bind(Label{2}), std::out_of_range);
  EXPECT_THROW(body.Emit(jump, Label{2}), std::out_of_range);
  body.Emit(jump, first);
  body.Bind(first);
  EXPECT_THROW(body.Bind(first), std::invalid_argument);
  body.Emit(jump, second);
  const auto unresolved = Bytes(body);

  EXPECT_THROW(body.Finalize(), std::invalid_argument);
  EXPECT_EQ(Bytes(body), unresolved);
  body.Bind(second);
  EXPECT_THROW(body.Finalize(), std::invalid_argument);
  body.Emit(nop);
  body.Finalize();
  body.Finalize();
  EXPECT_EQ(Bytes(body), (std::vector<std::uint8_t>{1, 5, 0, 0, 0, 1, 10, 0, 0, 0, 0}));
}

TEST(SourcePositions, MapsExecutionCursorsAndOutlivesTheWorkingBody) {
  OperationRegistry registry;
  RegisterCoreOperations(registry);
  const SourcePosition source{"module.bc", 17, 3};
  CodeStore store(64);
  FunctionBody prefix(registry, FunctionId{0});
  prefix.Emit(core::kBegin, 0, 0);
  prefix.Emit(core::kConst, 1);
  prefix.Emit(core::kEnd);
  prefix.Finalize();
  store.Append(prefix);

  {
    FunctionBody body(registry, FunctionId{1});
    body.Emit(core::kBegin, 0, 0);
    body.EmitAt(source, core::kConst, 42);
    body.Emit(core::kEnd);
    body.Finalize();
    EXPECT_EQ(store.Append(body), CodeIndex{15});
    EXPECT_EQ(store.Append(body), CodeIndex{30});
  }

  for (const CodeIndex entry : {CodeIndex{15}, CodeIndex{30}}) {
    EXPECT_FALSE(store.GetSourcePositionBefore(entry, entry));
    EXPECT_FALSE(store.GetSourcePositionBefore(entry, CodeIndex{entry.value + 9}));
    for (std::uint32_t offset = 10; offset <= 14; ++offset) {
      EXPECT_EQ(store.GetSourcePositionBefore(entry, CodeIndex{entry.value + offset}), source);
    }
    EXPECT_FALSE(store.GetSourcePositionBefore(entry, CodeIndex{entry.value + 15}));
    EXPECT_THROW(store.GetSourcePositionBefore(entry, CodeIndex{entry.value - 1}), std::out_of_range);
    EXPECT_THROW(store.GetSourcePositionBefore(entry, CodeIndex{entry.value + 16}), std::out_of_range);
  }
  EXPECT_THROW(store.GetSourcePositionBefore(CodeIndex{42}, CodeIndex{42}), std::out_of_range);
}

TEST(FunctionTable, PublishesReadyCodeAndReplacesTheEntry) {
  OperationRegistry registry;
  RegisterCoreOperations(registry);
  FunctionTable functions;
  const auto function = functions.Register("main");
  const auto other = functions.Register("other");
  EXPECT_THROW(functions.GetEntry(function), std::logic_error);
  EXPECT_THROW(functions.GetEntry(FunctionId{100}), std::out_of_range);

  FunctionBody body(registry, function);
  body.Emit(core::kBegin, 0, 0);
  body.Emit(core::kConst, 42);
  body.Emit(core::kEnd);
  body.Finalize();
  CodeStore store(32);
  const auto first = store.Append(body);
  EXPECT_THROW(functions.GetEntry(function), std::logic_error);
  functions.Publish(function, store, first);

  FunctionBody replacement(registry, function);
  replacement.Emit(core::kBegin, 0, 0);
  replacement.Emit(core::kConst, 7);
  replacement.Emit(core::kEnd);
  replacement.Finalize();
  const auto second = store.Append(replacement);
  EXPECT_EQ(functions.GetEntry(function), first);
  EXPECT_THROW(functions.Publish(other, store, second), std::invalid_argument);
  EXPECT_THROW(functions.Publish(function, store, CodeIndex{1}), std::out_of_range);
  EXPECT_THROW(functions.Publish(FunctionId{100}, store, second), std::out_of_range);
  EXPECT_EQ(functions.GetEntry(function), first);

  functions.Publish(function, store, second);
  EXPECT_EQ(functions.GetEntry(function), second);
}

}  // namespace
}  // namespace lama::execution
