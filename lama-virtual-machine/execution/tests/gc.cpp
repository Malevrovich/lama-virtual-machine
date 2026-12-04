#include "runtime/runtime_abi.hpp"
#include "support.hpp"

extern "C" void* LmakeString(aint length);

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
  EXPECT_EQ(end - roots, 4);  // Argument, older temporary, local and global.
  roots[2] = arguments[0];
  end[-1] = roots[1];
  const auto old_argument = arguments[0];
  const auto old_temporary = roots[1];
  LmakeString(BoxInteger(4096));
  EXPECT_NE(arguments[0], old_argument);
  EXPECT_NE(roots[1], old_temporary);
  EXPECT_EQ(roots[2], arguments[0]);
  EXPECT_EQ(end[-1], roots[1]);
  return BoxInteger(0);
}

void FinishGc(Vm& vm, OpId) {
  EXPECT_EQ(vm.Pop(), BoxInteger(0));
  const auto temporary = vm.Pop();
  EXPECT_EQ(vm.Globals().At(0), temporary);
  EXPECT_STREQ(reinterpret_cast<const char*>(temporary), "r");
  EXPECT_STREQ(reinterpret_cast<const char*>(vm.Values()[vm.Frames().Current().base.value]), "r");
  vm.Push(BoxInteger(0));
}

TEST_F(ExecutionSmoke, MovingGcUpdatesArgumentsTemporariesLocalsAndGlobals) {
  const auto make = vm.Functions().RegisterNative({0, MakeString});
  const auto collect = vm.Functions().RegisterNative({1, CollectWithRoots});
  const auto finish = vm.Operations().Register(
      {.mnemonic = "FINISH_GC",
       .stack = {.required = {.fixed_count = 2}, .popped = {.fixed_count = 2}, .pushed = {.fixed_count = 1}}},
      FinishGc);
  const auto root = vm.Functions().Register();
  auto body = Body(root, 0, 1);
  body.Emit(core::Call{}, make, 0);
  body.Emit(core::Call{}, make, 0);
  body.Emit(core::Call{}, collect, 1);
  body.Emit(finish);
  body.Emit(core::End{});
  Publish(std::move(body));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(0));
}

}  // namespace
}  // namespace lama::execution::test
