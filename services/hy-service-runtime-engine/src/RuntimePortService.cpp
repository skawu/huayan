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

}  // namespace huayan::infrastructure::runtime
