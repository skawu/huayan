#pragma once
/// Huayan V0.5.x — 运行引擎**端口适配器**（`#2836` 片 `b1` / `b2`；裁定 D61/D64/D65）
///
/// 角色：把 `huayan::infrastructure::runtime::RuntimeRepository`（进程内运行引擎仓储）
///       适配为**应用层端口**：
///         - `huayan::application::runtime::IEngineService`（实例装载/查询/卸载）（片 `b1`）
///         - `huayan::application::runtime::IRuleService`（规则注册/查询/评估/启停）（片 `b1`）
///         - `huayan::application::runtime::IActionService`（动作注册/请求/查询/确认/取消）（片 `b2`）
///
/// 为什么取"显式适配"而非"让仓储直接实现端口"（与片3 `MonitorAlarmService` 同范式）：
///   - **语义不一致**：仓储 `loadPackage → RuntimeInstance`、`unloadInstance → bool`，
///     端口 `loadRuntimePackage → RuntimeLoadResult`、`unloadRuntimeInstance → RuntimeLoadResult`；
///   - **层次一致**：仓储属 infrastructure，端口属 application；让仓储实现端口会把应用层语义
///     下沉（层次倒置）。适配器保持 `application（端口）← infrastructure（适配器）→ repository`。
///
/// 片 `b1` 方法 → 落地实现：
/// | 端口 | 落地 |
/// |---|---|
/// | `loadRuntimePackage(req) → RuntimeLoadResult` | `repo.loadPackage()` → 成功时 `{instanceId, true}`，抛出时 `{…, false, what()}` |
/// | `getRuntimeInstance(id) → optional` | `repo.getInstance()`；id 非法（仓储 `validateId` 抛错）⇒ `nullopt` |
/// | `listRuntimeInstances()` | `repo.listInstances()` |
/// | `unloadRuntimeInstance(id, requestedBy) → RuntimeLoadResult` | `repo.unloadInstance()`（bool → Result）；**`requestedBy` 不落地**（见有损点 1） |
/// | `getRuntimeStatus(id) → RuntimeStatus` | `repo.getStatus()`；id 非法 ⇒ 仅带 `instanceId` 的默认状态 |
/// | `registerRule(rule) → RuntimeRule` | `repo.registerRule()`（回传入参）；`ruleId` 为空 ⇒ 抛 `std::invalid_argument`（端口无失败通道） |
/// | `getRule(id) → optional` / `listRules()` | 直通 |
/// | `evaluateRule(req) → RuleEvaluationResult` | 直通（规则不存在 ⇒ 结果内 `errors` 说明，不抛错） |
/// | `enableRule(id)` / `disableRule(id)` | `repo.setRuleStatus(id, "active" / "disabled")`；规则不存在 ⇒ **no-op** |
///
/// 片 `b2`（`IActionService`）方法 → 落地实现：
/// | 端口 | 落地 |
/// |---|---|
/// | `registerAction(act) → RuntimeAction` | `repo.registerAction()`（回传入参）；`actionId` 为空 ⇒ 抛 `std::invalid_argument` |
/// | `requestAction(req) → ActionExecution` | `repo.executeAction()`（返回值即执行体）；`actionId` 为空 ⇒ 抛 `std::invalid_argument` |
/// | `getActionExecution(id) → optional` | `repo.getExecution()` 直通 |
/// | `listActionExecutions(actionId)` | `repo.listExecutions(actionId)`（`actionId` 为空 ⇒ 全部） |
/// | `confirmAction(id, operator_) → ActionResult` | `repo.confirmExecution()`；`operator_` **不落地**（有损点 4） |
/// | `cancelAction(id, operator_) → ActionResult` | `repo.cancelExecution()`；`operator_` **不落地**（有损点 4） |
///
/// 已登记的**有损点**（显式、不静默；口径按裁定 **D65** = "先登记有损，暂不改契约"）：
///   1. `unloadRuntimeInstance.requestedBy` 在核心 `RuntimeInstance`/`RuntimeLoadResult` 中**无落地位点**
///      ⇒ 本适配器不持久化该操作者信息（同片3 `AlarmAck::comment` 族）；如需审计，须先扩展核心模型（另开载体）。
///   2. 仓储自身不生成/校验规则 id 与时间戳 ⇒ `registerRule` 只做透传；空 `ruleId` 由适配器拒绝（抛错）。
///   3. `enableRule`/`disableRule` 对未知 `ruleId` 静默 no-op（端口签名为 `void`，无返回通道）。
///   4. **`confirmAction`/`cancelAction` 的 `operator_`** 在核心 `ActionExecution` 中**无落地位点**
///      ⇒ 不落地（与 1 同族，按 D65"先登记有损"）；如需审计，须先扩展核心模型。
///   5. **`requestAction` 不校验动作是否已注册**（仓储既有语义：直接执行）⇒ 未注册动作同样会被执行并产出执行体；
///      如需"必须先注册"约束，须由端口/应用层另定（本载体不改语义，仅登记）。
///
/// 线程：本类**无状态**、仅持仓储引用（不引入新状态）。
/// ⚠️ 但 `RuntimeRepository` **自身没有内部锁**（实测其私有成员仅有容器与计数器，无 mutex）
/// ⇒ 并发安全目前由"服务进程单线程 + 应用侧串行调用"承担；如需并发，须先给仓储加锁（另开载体，属 `#2836` 相邻项）。
///
/// 后续分片：`b3` = `IStateService`（见 `#2836` 分片方案与 D64；需先定 `valueId` 键形状与订阅语义）。

#include <huayan/application/runtime/IRuntimeServices.h>

#include <optional>
#include <string_view>
#include <vector>

#include "RuntimeRepository.h"

namespace huayan::infrastructure::runtime {

/// 应用层端口实现（`b1`：`IEngineService` + `IRuleService`；`b2`：`IActionService`）。
class RuntimePortService final : public application::runtime::IEngineService,
                                 public application::runtime::IRuleService,
                                 public application::runtime::IActionService
{
public:
    explicit RuntimePortService(RuntimeRepository& repository) noexcept
        : m_repo(repository) {}

    // ── IEngineService（b1）──────────────────────────────────────

    [[nodiscard]] domain::runtime::RuntimeLoadResult loadRuntimePackage(
        const domain::runtime::RuntimeLoadRequest& request) override;

    [[nodiscard]] std::optional<domain::runtime::RuntimeInstance> getRuntimeInstance(
        std::string_view instanceId) const override;

    [[nodiscard]] std::vector<domain::runtime::RuntimeInstance> listRuntimeInstances() const override;

    [[nodiscard]] domain::runtime::RuntimeLoadResult unloadRuntimeInstance(
        std::string_view instanceId, std::string_view requestedBy) override;

    [[nodiscard]] domain::runtime::RuntimeStatus getRuntimeStatus(
        std::string_view instanceId) const override;

    // ── IRuleService（b1）────────────────────────────────────────

    [[nodiscard]] domain::runtime::RuntimeRule registerRule(
        const domain::runtime::RuntimeRule& rule) override;

    [[nodiscard]] std::optional<domain::runtime::RuntimeRule> getRule(
        std::string_view ruleId) const override;

    [[nodiscard]] std::vector<domain::runtime::RuntimeRule> listRules() const override;

    [[nodiscard]] domain::runtime::RuleEvaluationResult evaluateRule(
        const domain::runtime::RuleEvaluationRequest& request) override;

    void enableRule(std::string_view ruleId) override;

    void disableRule(std::string_view ruleId) override;

    // ── IActionService（b2）──────────────────────────────────────

    [[nodiscard]] domain::runtime::RuntimeAction registerAction(
        const domain::runtime::RuntimeAction& action) override;

    [[nodiscard]] domain::runtime::ActionExecution requestAction(
        const domain::runtime::ActionRequest& request) override;

    [[nodiscard]] std::optional<domain::runtime::ActionExecution> getActionExecution(
        std::string_view executionId) const override;

    [[nodiscard]] std::vector<domain::runtime::ActionExecution> listActionExecutions(
        std::string_view actionId) const override;

    [[nodiscard]] domain::runtime::ActionResult confirmAction(
        std::string_view executionId, std::string_view operator_) override;

    [[nodiscard]] domain::runtime::ActionResult cancelAction(
        std::string_view executionId, std::string_view operator_) override;

private:
    RuntimeRepository& m_repo;
};

}  // namespace huayan::infrastructure::runtime
