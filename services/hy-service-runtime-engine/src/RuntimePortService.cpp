/// Huayan V0.5.x — RuntimePortService 实现（`#2836` 片 `b1`）。
/// 语义映射与有损点见头文件；本文件只做端口 → 仓储的委托与必要的错误语义转换。

#include "RuntimePortService.h"

#include <stdexcept>
#include <string>

namespace huayan::infrastructure::runtime {

// ─────────────────────────────────────────────────────────────────────
//  IEngineService
// ─────────────────────────────────────────────────────────────────────

domain::runtime::RuntimeLoadResult RuntimePortService::loadRuntimePackage(
    const domain::runtime::RuntimeLoadRequest& request)
{
    domain::runtime::RuntimeLoadResult result;
    try {
        const domain::runtime::RuntimeInstance inst = m_repo.loadPackage(request);
        result.instanceId = inst.instanceId;
        result.success = true;
        result.message = "loaded";
    } catch (const std::exception& ex) {
        // 仓储对非法 packageId 抛错（ENGINE_PARAM_ERROR）⇒ 端口以失败结果表达。
        result.success = false;
        result.message = ex.what();
    }
    return result;
}

std::optional<domain::runtime::RuntimeInstance> RuntimePortService::getRuntimeInstance(
    std::string_view instanceId) const
{
    try {
        return m_repo.getInstance(instanceId);
    } catch (const std::exception&) {
        // 端口语义：非法 id 视作"不存在"（仓储的 validateId 抛错不外泄）。
        return std::nullopt;
    }
}

std::vector<domain::runtime::RuntimeInstance> RuntimePortService::listRuntimeInstances() const
{
    return m_repo.listInstances();
}

domain::runtime::RuntimeLoadResult RuntimePortService::unloadRuntimeInstance(
    std::string_view instanceId, std::string_view requestedBy)
{
    // 有损点 1（D65）：`requestedBy` 在核心模型中无落地位点 ⇒ 不落地（仅保留签名以承载调用方意图）。
    (void)requestedBy;

    domain::runtime::RuntimeLoadResult result;
    result.instanceId = std::string(instanceId);
    try {
        const bool ok = m_repo.unloadInstance(instanceId);
        result.success = ok;
        result.message = ok ? "unloaded" : "instance not found";
    } catch (const std::exception& ex) {
        result.success = false;
        result.message = ex.what();
    }
    return result;
}

domain::runtime::RuntimeStatus RuntimePortService::getRuntimeStatus(
    std::string_view instanceId) const
{
    try {
        return m_repo.getStatus(instanceId);
    } catch (const std::exception&) {
        domain::runtime::RuntimeStatus fallback;
        fallback.instanceId = std::string(instanceId);
        return fallback;
    }
}

// ─────────────────────────────────────────────────────────────────────
//  IRuleService
// ─────────────────────────────────────────────────────────────────────

domain::runtime::RuntimeRule RuntimePortService::registerRule(
    const domain::runtime::RuntimeRule& rule)
{
    // 端口无失败通道 ⇒ 空 ruleId 直接拒绝，避免在仓储里落一条无法检索的规则。
    if (rule.ruleId.empty()) {
        throw std::invalid_argument("IRuleService::registerRule: ruleId is empty");
    }
    m_repo.registerRule(rule);
    return rule;
}

std::optional<domain::runtime::RuntimeRule> RuntimePortService::getRule(
    std::string_view ruleId) const
{
    return m_repo.getRule(ruleId);
}

std::vector<domain::runtime::RuntimeRule> RuntimePortService::listRules() const
{
    return m_repo.listRules();
}

domain::runtime::RuleEvaluationResult RuntimePortService::evaluateRule(
    const domain::runtime::RuleEvaluationRequest& request)
{
    return m_repo.evaluateRule(request);
}

void RuntimePortService::enableRule(std::string_view ruleId)
{
    // 有损点 3：未知 ruleId 为静默 no-op（端口签名为 void）。
    (void)m_repo.setRuleStatus(ruleId, "active");
}

void RuntimePortService::disableRule(std::string_view ruleId)
{
    (void)m_repo.setRuleStatus(ruleId, "disabled");
}

// ─────────────────────────────────────────────────────────────────────
//  IActionService（片 b2）
// ─────────────────────────────────────────────────────────────────────

domain::runtime::RuntimeAction RuntimePortService::registerAction(
    const domain::runtime::RuntimeAction& action)
{
    // 端口无失败通道 ⇒ 空 actionId 直接拒绝（同 registerRule）。
    if (action.actionId.empty()) {
        throw std::invalid_argument("IActionService::registerAction: actionId is empty");
    }
    m_repo.registerAction(action);
    return action;
}

domain::runtime::ActionExecution RuntimePortService::requestAction(
    const domain::runtime::ActionRequest& request)
{
    if (request.actionId.empty()) {
        throw std::invalid_argument("IActionService::requestAction: actionId is empty");
    }
    // 有损点 5：不校验动作是否已注册（仓储既有语义：直接执行并记为 succeeded）。
    return m_repo.executeAction(request);
}

std::optional<domain::runtime::ActionExecution> RuntimePortService::getActionExecution(
    std::string_view executionId) const
{
    return m_repo.getExecution(executionId);
}

std::vector<domain::runtime::ActionExecution> RuntimePortService::listActionExecutions(
    std::string_view actionId) const
{
    return m_repo.listExecutions(actionId);
}

domain::runtime::ActionResult RuntimePortService::confirmAction(
    std::string_view executionId, std::string_view operator_)
{
    // 有损点 4（D65）：`operator_` 在核心 `ActionExecution` 中无落地位点 ⇒ 不落地。
    (void)operator_;
    return m_repo.confirmExecution(executionId);
}

domain::runtime::ActionResult RuntimePortService::cancelAction(
    std::string_view executionId, std::string_view operator_)
{
    (void)operator_;
    return m_repo.cancelExecution(executionId);
}

// ─────────────────────────────────────────────────────────────────────
//  IStateService（片 b3；口径按裁定 D73：Q1=A / Q2=C / Q3=A）
// ─────────────────────────────────────────────────────────────────────

void RuntimePortService::putStateValue(const domain::runtime::RuntimeStateValue& value)
{
    // 有损点 6：仓储按 `stateKey(instanceId, name)` 存值，入参 `valueId` **不参与**存储/检索。
    m_repo.setStateValue(value);
}

std::optional<domain::runtime::RuntimeStateValue> RuntimePortService::getStateValue(
    std::string_view valueId) const
{
    // Q1=A：`valueId = "<instanceId>/<name>"`（与仓储 `stateKey()` 同一约定）。
    // 出于仓储 `validateId` 禁止 instanceId 含 '/'，按**首个** '/' 拆分唯一确定。
    const auto slash = valueId.find('/');
    if (slash == std::string_view::npos || slash == 0 || slash + 1 >= valueId.size()) {
        return std::nullopt;  // 形状非法 ⇒ 视作"不存在"（端口语义，不抛错）
    }
    return m_repo.getStateValue(valueId.substr(0, slash), valueId.substr(slash + 1));
}

std::vector<domain::runtime::RuntimeStateValue> RuntimePortService::listStateValues(
    std::string_view instanceId) const
{
    return m_repo.getInstanceState(instanceId);
}

domain::runtime::RuntimeStateSnapshot RuntimePortService::createSnapshot(
    std::string_view instanceId)
{
    // Q2=C：仓储侧按 `kMaxSnapshotsPerInstance` 做 FIFO 淘汰。
    return m_repo.snapshotState(instanceId);
}

std::optional<domain::runtime::RuntimeStateSnapshot> RuntimePortService::getSnapshot(
    std::string_view snapshotId) const
{
    return m_repo.getSnapshot(snapshotId);
}

domain::runtime::StateSubscription RuntimePortService::createSubscription(
    const domain::runtime::StateSubscription& subscription)
{
    // Q3=A（有损点 7）：只登记（补 id/status/createdAt），**不投递、无线程、无回调**。
    return m_repo.createSubscription(subscription);
}

void RuntimePortService::removeSubscription(std::string_view subscriptionId)
{
    // 端口签名为 void ⇒ 未知 id 的失败结果被忽略（静默 no-op）。
    (void)m_repo.removeSubscription(subscriptionId);
}

}  // namespace huayan::infrastructure::runtime
