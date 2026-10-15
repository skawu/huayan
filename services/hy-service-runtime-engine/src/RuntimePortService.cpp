/// Huayan RuntimePortService implementation.
/// #1437: identity-only `RuntimeLoadRequest` is no longer allowed to fabricate
/// a successful RuntimePackage load. Canonical package bytes must pass the
/// independent admission/activation path first.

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
    (void)request;
    domain::runtime::RuntimeLoadResult result;
    result.success = false;
    result.message =
        "RUNTIME_PACKAGE_BYTES_REQUIRED: identity-only RuntimeLoadRequest cannot "
        "admit or activate a RuntimePackage";
    return result;
}

std::optional<domain::runtime::RuntimeInstance> RuntimePortService::getRuntimeInstance(
    std::string_view instanceId) const
{
    try {
        return m_repo.getInstance(instanceId);
    } catch (const std::exception&) {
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
    (void)m_repo.setRuleStatus(ruleId, "active");
}

void RuntimePortService::disableRule(std::string_view ruleId)
{
    (void)m_repo.setRuleStatus(ruleId, "disabled");
}

// ─────────────────────────────────────────────────────────────────────
//  IActionService
// ─────────────────────────────────────────────────────────────────────

domain::runtime::RuntimeAction RuntimePortService::registerAction(
    const domain::runtime::RuntimeAction& action)
{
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
//  IStateService
// ─────────────────────────────────────────────────────────────────────

void RuntimePortService::putStateValue(const domain::runtime::RuntimeStateValue& value)
{
    m_repo.setStateValue(value);
}

std::optional<domain::runtime::RuntimeStateValue> RuntimePortService::getStateValue(
    std::string_view valueId) const
{
    const auto slash = valueId.find('/');
    if (slash == std::string_view::npos || slash == 0 || slash + 1 >= valueId.size()) {
        return std::nullopt;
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
    return m_repo.createSubscription(subscription);
}

void RuntimePortService::removeSubscription(std::string_view subscriptionId)
{
    (void)m_repo.removeSubscription(subscriptionId);
}

}  // namespace huayan::infrastructure::runtime
