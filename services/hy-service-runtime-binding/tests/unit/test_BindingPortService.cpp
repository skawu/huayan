/// `#2836` 片 b4 —— 绑定端口适配器单测（`BindingRepository` → `application::runtime::IBindingService`）
///
/// 断言口径：① 经**基类引用**调用；② 注册/查询/列举/删除的完整生命周期；
/// ③ `evaluateBinding` 的**既有 MVP 语义**（属性直映射成功；比较/三元表达式失败且经 `errors` 反馈；
/// 未注册绑定失败而非抛错）；④ 未知 id 删除为静默 no-op。

#include <huayan/application/runtime/IRuntimeServices.h>

#include "BindingPortService.h"
#include "BindingRepository.h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>

using huayan::application::runtime::IBindingService;
using huayan::domain::runtime::BindingInput;
using huayan::domain::runtime::RuntimeBinding;
using huayan::infrastructure::runtime::BindingPortService;
using huayan::infrastructure::runtime::BindingRepository;

namespace {

int passed = 0;
int failed = 0;

void CHECK(bool condition, const char* what)
{
    if (condition) {
        ++passed;
    } else {
        ++failed;
        std::cout << "  [FAIL] " << what << std::endl;
    }
}

std::string tempRoot()
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    auto dir = std::filesystem::temp_directory_path() / ("huayan_binding_port_" + std::to_string(stamp));
    std::filesystem::create_directories(dir);
    return dir.string();
}

}  // namespace

int main()
{
    const std::string root = tempRoot();
    BindingRepository repo(root);
    BindingPortService impl(repo);

    // ① 经基类引用调用
    IBindingService& port = impl;

    // ── ② 注册（id 生成 / 时间戳盖章）──
    RuntimeBinding spec;
    spec.instanceId = "inst-1";
    spec.inputExpression = "temperature";  // 端口语义：直映射键
    spec.outputProperty = "text";
    spec.outputType = "text";
    const auto binding = port.registerBinding(spec);
    CHECK(!binding.bindingId.empty(), "binding port: bindingId generated");
    CHECK(binding.createdAt > 0 && binding.updatedAt > 0, "binding port: timestamps stamped (seconds)");
    CHECK(binding.status == "active", "binding port: status preserved");

    // ── ③ 查询 / 列举 ──
    CHECK(port.getBinding(binding.bindingId).has_value(), "binding port: getBinding hit");
    CHECK(!port.getBinding("no-such-binding").has_value(), "binding port: getBinding miss ⇒ nullopt");
    CHECK(port.listBindings("inst-1").size() == 1, "binding port: list by instance");
    CHECK(port.listBindings("").size() == 1, "binding port: list all");

    // ── ④ evaluateBinding：既有 MVP 语义 ──
    BindingInput hit;
    hit.bindingId = binding.bindingId;
    hit.stateValues["temperature"] = "30";
    const auto ok = port.evaluateBinding(hit);
    CHECK(ok.success, "binding port: direct mapping evaluates");
    CHECK(ok.outputValue == "30", "binding port: mapped value returned");
    CHECK(!ok.evaluationId.empty() && ok.evaluatedAt > 0, "binding port: evaluation stamped");

    BindingInput miss;
    miss.bindingId = binding.bindingId;
    miss.stateValues["other"] = "1";
    const auto bad = port.evaluateBinding(miss);
    CHECK(!bad.success, "binding port: unmapped expression fails (no throw)");
    CHECK(!bad.errors.empty(), "binding port: failure carries errors");

    BindingInput unknown;
    unknown.bindingId = "no-such-binding";
    const auto absent = port.evaluateBinding(unknown);
    CHECK(!absent.success && !absent.errors.empty(), "binding port: unknown binding fails soft");

    // ── ⑤ 删除（含未知 id 静默 no-op）──
    port.removeBinding(binding.bindingId);
    CHECK(!port.getBinding(binding.bindingId).has_value(), "binding port: removed binding gone");
    CHECK(port.listBindings("").empty(), "binding port: list empty after removal");
    port.removeBinding("no-such-binding");  // 未知 ⇒ 静默 no-op

    std::cout << "test_BindingPortService: passed=" << passed << " failed=" << failed << std::endl;
    std::filesystem::remove_all(root);
    return failed == 0 ? 0 : 1;
}
