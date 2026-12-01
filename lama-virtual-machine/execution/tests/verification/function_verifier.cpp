#include "execution/verification/function_verifier.hpp"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "execution/code/code_store.hpp"
#include "execution/code/function_body.hpp"
#include "execution/code/function_table.hpp"
#include "execution/operations/core_operations.hpp"
#include "execution/operations/operation_registry.hpp"

namespace lama::execution {
namespace {

void Ignore(Vm&, OpId) {}

class FunctionVerifierTest : public testing::Test {
 protected:
  FunctionVerifierTest() { RegisterCoreOperations(operations); }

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
  FunctionBody missing(operations, FunctionId{7});
  missing.Emit(core::kConst, 1);
  missing.Emit(core::kEnd);
  ExpectInvalid(missing.Bytes(), 0, "must start with BEGIN");

  FunctionBody repeated(operations, FunctionId{7});
  repeated.Emit(core::kBegin, 0, 0);
  repeated.Emit(core::kBegin, 0, 1);
  repeated.Emit(core::kEnd);
  ExpectInvalid(repeated.Bytes(), 9, "BEGIN is only valid at entry");
}

TEST_F(FunctionVerifierTest, RequiresFinalEndAtAnInstructionBoundary) {
  while (operations.Size() <= 255 + core::kEnd.value) {
    operations.Register({.mnemonic = "FILLER"}, Ignore);
  }
  CodeStore store(64);
  for (const auto tail : {0, 1, 2}) {
    SCOPED_TRACE(tail);
    FunctionBody body(operations, FunctionId{7});
    body.Emit(core::kBegin, 0, 0);
    if (tail == 0) {
      body.Emit(core::kConst, 42);
    } else if (tail == 1) {
      // On Linux x86_64 the last byte of the native i32 operand is its high byte.
      body.Emit(core::kConst, core::kEnd.value << 24);
    } else {
      // The final byte equals END, but belongs to an extended opcode.
      body.Emit(OpId{255 + core::kEnd.value});
    }
    body.Finalize();
    ExpectInvalid(body.Bytes(), 9, "must end with END");
    EXPECT_THROW(store.Append(body), std::invalid_argument);
    EXPECT_EQ(store.Size(), 0);
  }
}

TEST_F(FunctionVerifierTest, RejectsUnknownAndIncompleteInstructions) {
  FunctionBody prefix(operations, FunctionId{7});
  prefix.Emit(core::kBegin, 0, 0);
  for (const auto tail : {std::initializer_list<std::uint8_t>{200}, {static_cast<std::uint8_t>(core::kConst.value), 1, 2, 3}, {255}, {255, 128}, {255, 128, 128}}) {
    std::vector<std::byte> code(prefix.Bytes().begin(), prefix.Bytes().end());
    for (const auto byte : tail) code.push_back(static_cast<std::byte>(byte));
    ExpectInvalid(code, 9, "");
  }
  ExpectInvalid(prefix.Bytes().first(8), 0, "truncated operands for BEGIN");
}

TEST_F(FunctionVerifierTest, RejectsEarlyAndRepeatedEnd) {
  CodeStore store(64);
  for (const auto tail : {0, 1, 2}) {
    SCOPED_TRACE(tail);
    FunctionBody body(operations, FunctionId{7});
    body.Emit(core::kBegin, 0, 0);
    body.Emit(core::kConst, 42);
    body.Emit(core::kEnd);
    if (tail != 0) body.Emit(core::kConst, 1);
    if (tail != 1) body.Emit(core::kEnd);
    body.Finalize();
    ExpectInvalid(body.Bytes(), 14, "END must be the final instruction");
    EXPECT_THROW(store.Append(body), std::invalid_argument);
    EXPECT_EQ(store.Size(), 0);
  }
}

TEST_F(FunctionVerifierTest, AcceptsEndBytesInOperandsAndExtendedOpcodesBeforeTheFinalEnd) {
  while (operations.Size() <= 255 + core::kEnd.value) {
    operations.Register({.mnemonic = "FILLER"}, Ignore);
  }
  FunctionBody body(operations, FunctionId{7});
  body.Emit(core::kBegin, 0, 0);
  body.Emit(core::kConst, core::kEnd.value << 24);
  body.Emit(OpId{255 + core::kEnd.value});
  body.Emit(core::kEnd);
  body.Finalize();
  CodeStore store(64);
  EXPECT_NO_THROW(store.Append(body));
}

TEST_F(FunctionVerifierTest, LeavesRuntimeStackAndLinkingChecksToTheirOwnStages) {
  FunctionBody body(operations, FunctionId{7});
  body.Emit(core::kBegin, 2, 1000);
  body.Emit(core::kEnd);
  EXPECT_NO_THROW(VerifyFunctionBody(body.Bytes(), operations, body.Owner()));
}

TEST_F(FunctionVerifierTest, FailedAppendPreservesCodeMetadataAndPublishedEntry) {
  FunctionTable functions;
  const auto main = functions.Register("main");
  const auto other = functions.Register("other");
  CodeStore store(64);
  FunctionBody ready(operations, main);
  ready.Emit(core::kBegin, 0, 0);
  ready.Emit(core::kConst, 42);
  ready.Emit(core::kEnd);
  ready.Finalize();
  const auto entry = store.Append(ready);
  functions.Publish(main, store, entry);
  const auto size = store.Size();
  const auto* address = store.Bytes().data();
  const std::vector<std::byte> bytes(store.Bytes().begin(), store.Bytes().end());
  const auto* metadata = &store.GetFunctionCode(entry);

  // Neither a replacement nor a different, uncalled function may enter the store unverified.
  for (const auto owner : {main, other}) {
    FunctionBody broken(operations, owner);
    broken.Emit(core::kBegin, 0, 0);
    broken.Emit(core::kConst, 1);
    broken.Finalize();
    EXPECT_THROW(functions.Publish(owner, store, store.Append(broken)), std::invalid_argument);
    EXPECT_EQ(store.Size(), size);
    EXPECT_EQ(store.Bytes().data(), address);
    EXPECT_EQ(std::vector<std::byte>(store.Bytes().begin(), store.Bytes().end()), bytes);
    EXPECT_EQ(&store.GetFunctionCode(entry), metadata);
    EXPECT_THROW(store.GetFunctionCode(CodeIndex{static_cast<std::uint32_t>(size)}), std::out_of_range);
    EXPECT_EQ(functions.GetEntry(main), entry);
    EXPECT_THROW(functions.GetEntry(other), std::logic_error);
  }
}

TEST_F(FunctionVerifierTest, RequiresFinalizationAfterTheLastEdit) {
  FunctionBody body(operations, FunctionId{7});
  body.Emit(core::kBegin, 0, 0);
  body.Emit(core::kEnd);
  CodeStore store(64);
  EXPECT_THROW(store.Append(body), std::logic_error);
  body.Finalize();
  EXPECT_NO_THROW(store.Append(body));

  FunctionBody edited(operations, FunctionId{7});
  edited.Emit(core::kBegin, 0, 0);
  edited.Finalize();
  edited.Emit(core::kConst, 1);
  edited.Emit(core::kEnd);
  EXPECT_THROW(store.Append(edited), std::logic_error);
  edited.Finalize();
  EXPECT_NO_THROW(store.Append(edited));
}

}  // namespace
}  // namespace lama::execution
