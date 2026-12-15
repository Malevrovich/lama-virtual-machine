#include <string>
#include <utility>

#include "diagnostics/format.hpp"
#include "support.hpp"

namespace lama::execution::test {
namespace {

code::SourcePosition Source(std::string module, std::size_t offset, std::uint32_t line) {
  return {std::move(module), diagnostics::DistributionOffset{offset}, line};
}

void PublishInvalidBody(Vm& vm, code::OpId) {
  const auto id = vm.Take<code::FunctionId>();
  code::FunctionBuilder body(vm.Operations(), id);
  body.EmitAt(Source("Math", 43, 40), code::core::Begin{}, 0, 2)
      .Emit(code::core::Const{}, 1)
      .EmitAt(Source("Inline", 84, 42), code::core::StoreFrame{}, 7)
      .Emit(code::core::End{});
  const code::FunctionUpdate update{id, std::move(body).Finalize()};
  code::PublishFunctions(vm.GetContext(), {&update, 1});
}

TEST_F(ExecutionSmoke, NestedPublicationKeepsItsOwnCoordinates) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  const auto target = Constant(1);
  vm.Functions().SetDiagnosticName(root, "Main.run");
  vm.Functions().SetDiagnosticName(target, "Math.foo");
  const auto publish = vm.Operations().RegisterExtended(
      {.mnemonic = "PUBLISH", .operands = {code::OperandKind::kFunctionId}}, PublishInvalidBody);
  auto main = Body(root);
  main.EmitAt(Source("Main", 50, 17), publish, target).Emit(code::core::End{});
  Publish(std::move(main));

  try {
    RunOnce(vm, root);
    FAIL();
  } catch (const diagnostics::Error& error) {
    diagnostics::FormatOptions options{.sources = {"Inline.lama", "Main.lama"}};
    const std::string reason = "Verification error: frame slot 7 is out of range (frame size: 2)";
    EXPECT_EQ(FormatError(error, options), "At Inline.lama:42, in Math.foo\n" + reason);
    options.debug = true;
    EXPECT_EQ(FormatError(error, options),
              "At Inline.lama:42, in Math.foo\nAt distribution-bytecode offset 0x00000054\n"
              "At executable bytecode offset 0x0000000e\n" +
                  reason +
                  "\n\nWhile publishing\nWhile executing Main.run at Main.lama:17\n"
                  "  At distribution-bytecode offset 0x00000032\n  At executable bytecode offset 0x00000009");
  }
  EXPECT_EQ(RunOnce(vm, target), BoxInteger(1));
}

void Replace(Vm& vm, code::OpId) {
  const auto id = vm.Take<code::FunctionId>();
  code::FunctionBuilder body(vm.Operations(), id);
  body.EmitAt(Source("New", 0, 1), code::core::Begin{}, 0, 0).Emit(code::core::Const{}, 42).Emit(code::core::End{});
  const code::FunctionUpdate update{id, std::move(body).Finalize()};
  code::PublishFunctions(vm.GetContext(), {&update, 1});
}

TEST_F(ExecutionSmoke, FailingActiveVersionSurvivesReplacement) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  const auto leaf = vm.Functions().Register(code::Arity::Exact(0));
  vm.Functions().SetDiagnosticName(root, "Main.run");
  const auto replace =
      vm.Operations().Register({.mnemonic = "REPLACE", .operands = {code::OperandKind::kFunctionId}}, Replace);
  code::FunctionBuilder callee(vm.Operations(), leaf);
  callee.EmitAt(Source("Old", 43, 1), code::core::Begin{}, 0, 0);
  callee.Emit(replace, leaf).Emit(code::core::Const{}, 10).Emit(code::core::Const{}, 0);
  const auto site = callee.Position();
  callee.EmitAt(Source("Old", 55, 3), code::core::Div{}).Emit(code::core::End{});
  Publish(std::move(callee));
  auto main = Body(root);
  main.EmitAt(Source("Main", 50, 17), code::core::Call{}, leaf, 0).Emit(code::core::End{});
  Publish(std::move(main));

  try {
    RunOnce(vm, root);
    FAIL();
  } catch (const diagnostics::Error& error) {
    ASSERT_EQ(error.Frames().size(), 2);
    EXPECT_EQ(error.Frames()[0].location.executable, site);
    EXPECT_EQ(error.Frames()[1].location.source, Source("Main", 50, 17));
    EXPECT_EQ(error.Frames()[1].location.executable, code::BodyOffset{9});
    EXPECT_EQ(FormatError(error, {.sources = {"Old.lama"}}),
              "At Old.lama:3, during execution of Main.run\nRuntime error: division by zero");
    const auto debug = FormatError(error, {.debug = true});
    EXPECT_TRUE(debug.starts_with("At Old.bc 0x00000037, during execution of unnamed function at 0x0000002b"));
    EXPECT_NE(debug.find("Called from Main.run"), std::string::npos);
  }
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(42));
}

}  // namespace
}  // namespace lama::execution::test
