#include <exception>
#include <iostream>
#include <utility>

#include "execution/code/function_builder.hpp"
#include "execution/operations/core_operations.hpp"
#include "execution/runtime/runtime_functions.hpp"
#include "execution/values/value.hpp"
#include "execution/vm/vm.hpp"

namespace {

struct ModuleFinished {
  lama::execution::Value result;
};

}  // namespace

int main() {
  try {
    using namespace lama::execution;

    Vm vm({.code_capacity = 64, .value_stack_capacity = 1, .activation_stack_capacity = 1, .function_capacity = 2});
    const auto write = RegisterWrite(vm.Functions());
    const auto module = vm.Functions().Register();

    FunctionBuilder builder(vm.Operations(), module);
    builder.Emit(core::Begin{}, 2, 0);
    builder.Emit(core::Const{}, 42);
    builder.Emit(core::Call{}, write, 1);
    builder.Emit(core::End{});

    const auto body = std::move(builder).Finalize();
    const auto entry = vm.Code().Append(body);
    vm.Functions().Publish(module, vm.Code(), entry);
    vm.RunModule(module, [](const Value& result) { throw ModuleFinished{result}; });
  } catch (const ModuleFinished& finished) {
    return finished.result == lama::execution::BoxInteger(0) ? 0 : 1;
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
