#include "execution/verification/function_verifier.hpp"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "execution/code/code_store.hpp"
#include "execution/code/function_builder.hpp"
#include "execution/code/function_table.hpp"
#include "execution/operations/core_operations.hpp"
#include "execution/operations/operation_registry.hpp"

namespace lama::execution {
namespace {

void Ignore(Vm&, OpId) {}

class FunctionVerifierTest : public testing::Test {
 protected:
  void ExpectInvalid(std::span<const std::byte> code, std::size_t offset, const std::string& reason) {
    try {
      VerifyFunctionBody(code, operations, FunctionId{7});
      FAIL() << "invalid function accepted";
    } catch (const std::invalid_argument& error) {
      const std::string message = error.what();
      EXPECT_NE(message.find("FunctionId 7 at body offset " + std::to_string(offset) + ":"), std::string::npos);
      EXPECT_NE(message.find(reason), std::string::npos);
    }
  }

  OperationRegistry operations;
};

TEST_F(FunctionVerifierTest, RequiresBeginOnlyAtEntry) {
  ExpectInvalid({}, 0, "empty");
  FunctionBuilder empty(operations, FunctionId{7});
  CodeStore store(operations, 64);
  EXPECT_THROW(store.Append(std::move(empty).Finalize()), std::invalid_argument);
  EXPECT_EQ(store.Size(), 0);

  FunctionBuilder missing(operations, FunctionId{7});
  missing.Emit(core::Const::id, 1);
  missing.Emit(core::End::id);
  ExpectInvalid(missing.Bytes(), 0, "must start with BEGIN");

  FunctionBuilder repeated(operations, FunctionId{7});
  repeated.Emit(core::Begin::id, 0, 0);
  repeated.Emit(core::Begin::id, 0, 1);
  repeated.Emit(core::End::id);
  ExpectInvalid(repeated.Bytes(), 9, "BEGIN is only valid at entry");
}

TEST_F(FunctionVerifierTest, RequiresFinalEndAtAnInstructionBoundary) {
  while (operations.Size() <= 255 + core::End::id.value) {
    operations.Register({.mnemonic = "FILLER"}, Ignore);
  }
  CodeStore store(operations, 64);
  for (const auto tail : {0, 1, 2}) {
    SCOPED_TRACE(tail);
    FunctionBuilder body(operations, FunctionId{7});
    body.Emit(core::Begin::id, 0, 0);
    if (tail == 0) {
      body.Emit(core::Const::id, 42);
    } else if (tail == 1) {
      // On Linux x86_64 the last byte of the native i32 operand is its high byte.
      body.Emit(core::Const::id, core::End::id.value << 24);
    } else {
      // The final byte equals END, but belongs to an extended opcode.
      body.Emit(OpId{255 + core::End::id.value});
    }

    ExpectInvalid(body.Bytes(), 9, "must end with END");
    EXPECT_THROW(store.Append(std::move(body).Finalize()), std::invalid_argument);
    EXPECT_EQ(store.Size(), 0);
  }
}

TEST_F(FunctionVerifierTest, RejectsUnknownAndIncompleteInstructions) {
  FunctionBuilder prefix(operations, FunctionId{7});
  prefix.Emit(core::Begin::id, 0, 0);
  for (const auto tail : {std::initializer_list<std::uint8_t>{200}, {static_cast<std::uint8_t>(core::Const::id.value), 1, 2, 3}, {255}, {255, 128}, {255, 128, 128}}) {
    std::vector<std::byte> code(prefix.Bytes().begin(), prefix.Bytes().end());
    for (const auto byte : tail) code.push_back(static_cast<std::byte>(byte));
    ExpectInvalid(code, 9, "");
  }
  ExpectInvalid(prefix.Bytes().first(8), 0, "truncated operands for BEGIN");
}

TEST_F(FunctionVerifierTest, RejectsEarlyAndRepeatedEnd) {
  CodeStore store(operations, 64);
  for (const auto tail : {0, 1, 2}) {
    SCOPED_TRACE(tail);
    FunctionBuilder body(operations, FunctionId{7});
    body.Emit(core::Begin::id, 0, 0);
    body.Emit(core::Const::id, 42);
    body.Emit(core::End::id);
    if (tail != 0) body.Emit(core::Const::id, 1);
    if (tail != 1) body.Emit(core::End::id);

    ExpectInvalid(body.Bytes(), 14, "END must be the final instruction");
    EXPECT_THROW(store.Append(std::move(body).Finalize()), std::invalid_argument);
    EXPECT_EQ(store.Size(), 0);
  }
}

TEST_F(FunctionVerifierTest, AcceptsEndBytesInOperandsAndExtendedOpcodesBeforeTheFinalEnd) {
  while (operations.Size() <= 255 + core::End::id.value) {
    operations.Register({.mnemonic = "FILLER"}, Ignore);
  }
  FunctionBuilder body(operations, FunctionId{7});
  body.Emit(core::Begin::id, 0, 0);
  body.Emit(core::Const::id, core::End::id.value << 24);
  body.Emit(OpId{255 + core::End::id.value});
  body.Emit(core::End::id);

  CodeStore store(operations, 64);
  EXPECT_NO_THROW(store.Append(std::move(body).Finalize()));
}

TEST_F(FunctionVerifierTest, LeavesRuntimeStackAndLinkingChecksToTheirOwnStages) {
  FunctionBuilder body(operations, FunctionId{7});
  body.Emit(core::Begin::id, 2, 1000);
  body.Emit(core::End::id);
  EXPECT_NO_THROW(VerifyFunctionBody(body.Bytes(), operations, body.Owner()));
}

TEST_F(FunctionVerifierTest, FailedAppendPreservesCodeMetadataAndPublishedEntry) {
  FunctionTable functions;
  const auto main = functions.Register("main");
  const auto other = functions.Register("other");
  CodeStore store(operations, 64);
  FunctionBuilder ready(operations, main);
  ready.Emit(core::Begin::id, 0, 0);
  ready.Emit(core::Const::id, 42);
  ready.Emit(core::End::id);

  const auto entry = store.Append(std::move(ready).Finalize());
  functions.Publish(main, store, entry);
  const auto size = store.Size();
  const auto* address = store.Bytes().data();
  const std::vector<std::byte> bytes(store.Bytes().begin(), store.Bytes().end());
  const auto* metadata = &store.GetFunctionCode(entry);

  // Neither a replacement nor a different, uncalled function may enter the store unverified.
  for (const auto owner : {main, other}) {
    FunctionBuilder broken(operations, owner);
    broken.Emit(core::Begin::id, 0, 0);
    broken.Emit(core::Const::id, 1);

    EXPECT_THROW(functions.Publish(owner, store, store.Append(std::move(broken).Finalize())), std::invalid_argument);
    EXPECT_EQ(store.Size(), size);
    EXPECT_EQ(store.Bytes().data(), address);
    EXPECT_EQ(std::vector<std::byte>(store.Bytes().begin(), store.Bytes().end()), bytes);
    EXPECT_EQ(&store.GetFunctionCode(entry), metadata);
    EXPECT_THROW(store.GetFunctionCode(CodeIndex{static_cast<std::uint32_t>(size)}), std::out_of_range);
    EXPECT_EQ(functions.GetEntry(main), entry);
    EXPECT_THROW(functions.GetEntry(other), std::logic_error);
  }
}

TEST_F(FunctionVerifierTest, UsesTheStoreRegistryForVerification) {
  OperationRegistry source_registry;
  const auto extra = source_registry.Register({.mnemonic = "EXTRA"}, Ignore);
  FunctionBuilder builder(source_registry, FunctionId{7});
  builder.Emit(core::Begin::id, 0, 0);
  builder.Emit(core::Const::id, 42);
  builder.Emit(extra);
  builder.Emit(core::End::id);
  const auto body = std::move(builder).Finalize();

  CodeStore store(operations, 64);
  EXPECT_THROW(store.Append(body), std::invalid_argument);
  EXPECT_EQ(store.Size(), 0);

  EXPECT_EQ(operations.Register({.mnemonic = "EXTRA"}, Ignore), extra);
  EXPECT_NO_THROW(store.Append(body));
}

TEST_F(FunctionVerifierTest, MovesBuilderStorageAndCanStartAnotherAssembly) {
  FunctionBuilder builder(operations, FunctionId{7});
  builder.Emit(core::Begin::id, 0, 0);
  builder.EmitAt(SourcePosition{.module = "first.bc", .byte_offset = 17}, core::Const::id, 42);
  builder.Emit(core::End::id);
  const auto* storage = builder.Bytes().data();
  const auto ready = std::move(builder).Finalize();
  EXPECT_EQ(ready.Bytes().data(), storage);
  EXPECT_TRUE(builder.Bytes().empty());

  builder.Emit(core::Begin::id, 0, 0);
  builder.Emit(core::Const::id, 1);
  builder.Emit(core::End::id);
  const auto next = std::move(builder).Finalize();
  CodeStore store(operations, 64);
  const auto first_entry = store.Append(ready);
  const auto next_entry = store.Append(next);
  const auto source = store.GetSourcePositionBefore(first_entry, CodeIndex{first_entry.value + 11});
  ASSERT_TRUE(source);
  EXPECT_EQ(source->module, "first.bc");
  EXPECT_EQ(source->byte_offset, 17);
  EXPECT_FALSE(store.GetSourcePositionBefore(next_entry, CodeIndex{next_entry.value + 11}));
  EXPECT_NO_THROW(store.Append(ready));
}

}  // namespace
}  // namespace lama::execution
