#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "code/functions/function_builder.hpp"
#include "code/functions/function_update.hpp"
#include "code/operations/core_operations.hpp"
#include "execution/vm/vm.hpp"
#include "runtime/native_arguments.hpp"
#include "runtime/value.hpp"
#include "verification/function_publication.hpp"

namespace lama::execution::test {

using runtime::BoxInteger;
using runtime::NativeArguments;
using runtime::UnboxInteger;
using runtime::Value;

struct Finished {
  Value result;
};

inline Value RunOnce(Vm& vm, code::FunctionId function) {
  try {
    vm.RunModule(function, [](const Value& result) { throw Finished{result}; });
  } catch (const Finished& finished) {
    return finished.result;
  }
}

class ExecutionSmoke : public testing::Test {
 protected:
  static constexpr std::size_t kValueStackCapacity = 8;

  void SetUp() override { vm.Globals().Allocate(1); }
  void TearDown() override;
  code::FunctionBuilder Body(code::FunctionId owner, std::uint32_t arguments = 0, std::uint32_t locals = 0);
  code::FunctionUpdate PrepareUpdate(code::FunctionBuilder&& body);
  void Publish(code::FunctionBuilder&& body);
  void PublishConstant(code::FunctionId function, int value);
  code::FunctionId Constant(int value);
  void ExpectError(code::FunctionId function, std::string_view message);

  Vm vm{{.code_capacity = 1024,
         .code_version_capacity = 8,
         .value_stack_capacity = kValueStackCapacity,
         .activation_stack_capacity = 4,
         .function_capacity = 8,
         .global_capacity = 1,
         .literal_capacity = 1,
         .closure_buffer_capacity = 2}};
};

inline void ExecutionSmoke::TearDown() {
  EXPECT_TRUE(vm.Frames().Empty());
  EXPECT_EQ(vm.Operands().Pointer(), vm.Operands().Origin());
}

inline code::FunctionBuilder ExecutionSmoke::Body(code::FunctionId owner, std::uint32_t arguments,
                                                  std::uint32_t locals) {
  code::FunctionBuilder body(vm.Operations(), owner);
  body.Emit(code::core::Begin{}, arguments, locals);
  return body;
}

inline code::FunctionUpdate ExecutionSmoke::PrepareUpdate(code::FunctionBuilder&& body) {
  const auto owner = body.Owner();
  return {owner, std::move(body).Finalize()};
}

inline void ExecutionSmoke::Publish(code::FunctionBuilder&& body) {
  auto update = PrepareUpdate(std::move(body));
  code::PublishFunctions(vm.GetContext(), {&update, 1});
}

inline void ExecutionSmoke::PublishConstant(code::FunctionId function, int value) {
  auto body = Body(function);
  body.Emit(code::core::Const{}, value).Emit(code::core::End{});
  Publish(std::move(body));
}

inline code::FunctionId ExecutionSmoke::Constant(int value) {
  const auto function = vm.Functions().Register(code::Arity::Exact(0));
  PublishConstant(function, value);
  return function;
}

inline void ExecutionSmoke::ExpectError(code::FunctionId function, std::string_view message) {
  try {
    RunOnce(vm, function);
    FAIL() << "invalid program succeeded";
  } catch (const diagnostics::Error& error) {
    EXPECT_EQ(error.what(), message);
    ASSERT_FALSE(error.Frames().empty());
    EXPECT_EQ(error.Frames().front().stage, diagnostics::Stage::kExecution);
  }
}

}  // namespace lama::execution::test
