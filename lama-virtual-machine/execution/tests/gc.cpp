#include <array>
#include <utility>

#include "code/values/scoped_root.hpp"
#include "execution/runtime/runtime_context.hpp"
#include "support.hpp"

namespace lama::execution::test {
namespace {

Value CollectWithRoots(NativeArguments arguments) {
  auto* roots = reinterpret_cast<Value*>(__gc_stack_top) + 1;
  auto* end = reinterpret_cast<Value*>(__gc_stack_bottom);
  if (end - roots != 4) {
    ADD_FAILURE() << "expected argument, older temporary, local and global roots";
    return BoxInteger(0);
  }
  roots[2] = arguments[0];
  end[-1] = roots[1];
  const auto old_argument = arguments[0];
  const auto old_temporary = roots[1];
  void* object = reinterpret_cast<void*>(old_argument);
  ScopedRoot root{object};
  gc_alloc(0);
  EXPECT_NE(arguments[0], old_argument);
  EXPECT_EQ(reinterpret_cast<Value>(object), arguments[0]);
  EXPECT_NE(roots[1], old_temporary);
  EXPECT_EQ(roots[2], arguments[0]);
  EXPECT_EQ(end[-1], roots[1]);
  return BoxInteger(0);
}

void FinishGc(Vm& vm, code::OpId) {
  auto& operands = vm.Operands();
  const auto base = vm.Frames().Current().base;
  EXPECT_EQ(operands.Pop(base), BoxInteger(0));
  const auto temporary = operands.Pop(base);
  EXPECT_EQ(vm.Globals().At(0), temporary);
  EXPECT_STREQ(reinterpret_cast<const char*>(temporary), "r");
  EXPECT_STREQ(reinterpret_cast<const char*>(vm.Values()[base.value]), "r");
  operands.Push(BoxInteger(0));
}

TEST_F(ExecutionSmoke, MovingGcUpdatesArgumentsTemporariesLocalsAndGlobals) {
  const auto collect = vm.Functions().RegisterNative({code::Arity::Exact(1), CollectWithRoots});
  const auto finish = vm.Operations().Register(
      {.mnemonic = "FINISH_GC",
       .stack = {.required = {.fixed_count = 2}, .popped = {.fixed_count = 2}, .pushed = {.fixed_count = 1}}},
      FinishGc);
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  auto body = Body(root, 0, 1);
  const auto literal = vm.Literals().Append("r");
  body.Emit(code::core::String{}, literal)
      .Emit(code::core::String{}, literal)
      .Emit(code::core::Call{}, collect, 1)
      .Emit(finish)
      .Emit(code::core::End{});
  Publish(std::move(body));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(0));
}

TEST(ScopedRootTest, UnwindsInReverseOrderOnException) {
  RuntimeContext runtime;
  runtime.Initialize();
  void* first = nullptr;
  void* second = nullptr;
  ScopedRoot outer{first};
  const auto fail = [&] {
    ScopedRoot inner{second};
    throw diagnostics::Error("adapter failed");
  };
  EXPECT_THROW(fail(), diagnostics::Error);
}

TEST_F(ExecutionSmoke, MovingGcUpdatesHostArgumentsDuringEofCallback) {
  const auto producer = vm.Functions().Register(code::Arity::Exact(0));
  auto producer_body = Body(producer);
  producer_body.Emit(code::core::String{}, vm.Literals().Append("r")).Emit(code::core::End{});
  Publish(std::move(producer_body));
  const std::array arguments{RunOnce(vm, producer)};

  const auto load_argument = vm.Operations().Register(
      {.mnemonic = "LOAD_ROOT_ARGUMENT", .stack = {.pushed = {.fixed_count = 1}}},
      [](Vm& vm, code::OpId) { vm.Operands().Push(vm.Values()[vm.Frames().Current().base.value]); });
  const auto root = vm.Functions().Register(code::Arity::Exact(1));
  auto body = Body(root, 1);
  body.Emit(load_argument).Emit(code::core::End{});
  Publish(std::move(body));

  int callbacks = 0;
  Value moved{};
  try {
    vm.RunModule(root, arguments, [&](const Value& result) {
      if (++callbacks == 1) {
        EXPECT_EQ(result, arguments.front());
        gc_alloc(0);
        EXPECT_NE(result, arguments.front());
        moved = result;
        return;
      }
      EXPECT_EQ(result, moved);
      EXPECT_STREQ(reinterpret_cast<const char*>(result), "r");
      throw Finished{result};
    });
  } catch (const Finished&) {
  }
  EXPECT_EQ(callbacks, 2);
}

}  // namespace
}  // namespace lama::execution::test
