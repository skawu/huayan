#pragma once
/// Huayan V0.5.x — 绑定端口适配器（`#2836` 片 `b4`）
///
/// 角色：把 `huayan::infrastructure::runtime::BindingRepository`（运行绑定仓储）
///       适配为应用层端口 `huayan::application::runtime::IBindingService`。
///
/// 映射口径：
/// | 端口 | 落地 |
/// |---|---|
/// | `registerBinding(b) → RuntimeBinding` | `repo.registerBinding()`（`bindingId` 空则生成 `bind_*`；`createdAt`/`updatedAt` = **秒**） |
/// | `getBinding(id) → optional` | `repo.getBinding()` |
/// | `listBindings(instanceId) → vector` | `repo.listBindings()`（`instanceId` 空 ⇒ 全部） |
/// | `evaluateBinding(input) → BindingEvaluation` | `repo.evaluate()`（**既有 MVP 语义**：`inputExpression` 若命中 `stateValues` 的键 ⇒ 直接映射并 `success=true`；否则 `success=false` 且 `errors` 记"表达式评估未实现"） |
/// | `removeBinding(id)` | `repo.removeBinding()`（片 b4 新增仓储能力）；未知 id ⇒ 静默 no-op（端口签名为 `void`） |
///
/// **有损点（延续 D65 登记范式）**
///   1. **`evaluateOutput`（`BindingOutput`）未纳入端口契约**：仓储具备（在 `evaluate` 之上包一层、
///      `property` 固定 `"value"`），但 `IBindingService` 只声明 `evaluateBinding` ⇒ 端口调用方拿不到
///      `BindingOutput`；如需须扩端口（契约级变更，本载体不做，仅登记）。
///   2. **表达式求值能力受限**（仓储既有实现，非本适配层引入）：仅支持"属性直映射"，
///      形如 `temperature > 30 ? 'danger' : 'normal'` 的**三元/比较表达式一律失败**
///      （`success=false` + `errors` 提示）。端口调用方须按"失败即未支持"处理，不可假定已求值。
///   3. **`status` 字段不参与端口语义**：注册时保留入参 `status`（缺省 `"active"`），
///      端口无启停方法（`RuntimeRepository` 侧的规则启停与之无关）⇒ 启停须经仓储或后续扩端口。

#include <huayan/application/runtime/IRuntimeServices.h>

#include "BindingRepository.h"

namespace huayan::infrastructure::runtime {

/// 应用层端口实现（`b4`：`IBindingService`）。
class BindingPortService final : public application::runtime::IBindingService
{
public:
    explicit BindingPortService(BindingRepository& repo) : m_repo(repo) {}

    [[nodiscard]] domain::runtime::RuntimeBinding registerBinding(
        const domain::runtime::RuntimeBinding& binding) override;

    [[nodiscard]] std::optional<domain::runtime::RuntimeBinding> getBinding(
        std::string_view bindingId) const override;

    [[nodiscard]] std::vector<domain::runtime::RuntimeBinding> listBindings(
        std::string_view instanceId) const override;

    [[nodiscard]] domain::runtime::BindingEvaluation evaluateBinding(
        const domain::runtime::BindingInput& input) override;

    void removeBinding(std::string_view bindingId) override;

private:
    BindingRepository& m_repo;
};

}  // namespace huayan::infrastructure::runtime
