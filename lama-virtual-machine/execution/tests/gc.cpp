#include <array>
#include <runtime_common.h>

#include "support.hpp"

extern "C" void* LmakeString(aint length);
extern "C" void* gc_alloc(std::size_t size);

namespace lama::execution::test {
namespace {

Value MakeString(NativeArguments) {
  auto* contents = static_cast<char*>(LmakeString(BoxInteger(8)));
  contents[0] = 'r';
  contents[1] = '\0';
  return reinterpret_cast<Value>(contents);
}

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
  gc_alloc(0);
  EXPECT_NE(arguments[0], old_argument);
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
  const auto make = vm.Functions().RegisterNative({0, MakeString});
  const auto collect = vm.Functions().RegisterNative({1, CollectWithRoots});
  const auto finish = vm.Operations().Register(
      {.mnemonic = "FINISH_GC",
       .stack = {.required = {.fixed_count = 2}, .popped = {.fixed_count = 2}, .pushed = {.fixed_count = 1}}},
      FinishGc);
  const auto root = vm.Functions().Register(0);
  auto body = Body(root, 0, 1);
  body.Emit(code::core::Call{}, make, 0)
      .Emit(code::core::Call{}, make, 0)
      .Emit(code::core::Call{}, collect, 1)
      .Emit(finish)
      .Emit(code::core::End{});
  Publish(std::move(body));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(0));
}

TEST_F(ExecutionSmoke, MovingGcUpdatesHostArgumentsDuringEofCallback) {
  const auto make = vm.Functions().RegisterNative({0, MakeString});
  const auto producer = vm.Functions().Register(0);
  auto producer_body = Body(producer);
  producer_body.Emit(code::core::Call{}, make, 0).Emit(code::core::End{});
  Publish(std::move(producer_body));
  const std::array arguments{RunOnce(vm, producer)};

  const auto load_argument = vm.Operations().Register(
      {.mnemonic = "LOAD_ROOT_ARGUMENT", .stack = {.pushed = {.fixed_count = 1}}},
      [](Vm& vm, code::OpId) { vm.Operands().Push(vm.Values()[vm.Frames().Current().base.value]); });
  const auto root = vm.Functions().Register(1);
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
