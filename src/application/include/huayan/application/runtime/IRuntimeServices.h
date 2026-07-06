#pragma once

#include <huayan/domain/runtime/RuntimeModels.h>

#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::runtime {

// ── IEngineService ──────────────────────────────────────

class IEngineService {
public:
    virtual ~IEngineService() = default;
    [[nodiscard]] virtual domain::runtime::RuntimeLoadResult loadRuntimePackage(
        const domain::runtime::RuntimeLoadRequest& request) = 0;
    [[nodiscard]] virtual std::optional<domain::runtime::RuntimeInstance> getRuntimeInstance(
        std::string_view instanceId) const = 0;
    [[nodiscard]] virtual std::vector<domain::runtime::RuntimeInstance> listRuntimeInstances() const = 0;
    [[nodiscard]] virtual domain::runtime::RuntimeLoadResult unloadRuntimeInstance(
        std::string_view instanceId, std::string_view requestedBy) = 0;
    [[nodiscard]] virtual domain::runtime::RuntimeStatus getRuntimeStatus(
        std::string_view instanceId) const = 0;
};

// ── IStateService ───────────────────────────────────────

class IStateService {
public:
    virtual ~IStateService() = default;
    virtual void putStateValue(const domain::runtime::RuntimeStateValue& value) = 0;
    [[nodiscard]] virtual std::optional<domain::runtime::RuntimeStateValue> getStateValue(
        std::string_view valueId) const = 0;
    [[nodiscard]] virtual std::vector<domain::runtime::RuntimeStateValue> listStateValues(
        std::string_view instanceId) const = 0;
    [[nodiscard]] virtual domain::runtime::RuntimeStateSnapshot createSnapshot(
        std::string_view instanceId) = 0;
    [[nodiscard]] virtual std::optional<domain::runtime::RuntimeStateSnapshot> getSnapshot(
        std::string_view snapshotId) const = 0;
    [[nodiscard]] virtual domain::runtime::StateSubscription createSubscription(
        const domain::runtime::StateSubscription& subscription) = 0;
    virtual void removeSubscription(std::string_view subscriptionId) = 0;
};

// ── IRuleService ────────────────────────────────────────

class IRuleService {
public:
    virtual ~IRuleService() = default;
    [[nodiscard]] virtual domain::runtime::RuntimeRule registerRule(
        const domain::runtime::RuntimeRule& rule) = 0;
    [[nodiscard]] virtual std::optional<domain::runtime::RuntimeRule> getRule(
        std::string_view ruleId) const = 0;
    [[nodiscard]] virtual std::vector<domain::runtime::RuntimeRule> listRules() const = 0;
    [[nodiscard]] virtual domain::runtime::RuleEvaluationResult evaluateRule(
        const domain::runtime::RuleEvaluationRequest& request) = 0;
    virtual void enableRule(std::string_view ruleId) = 0;
    virtual void disableRule(std::string_view ruleId) = 0;
};

// ── IActionService ─────────────────────────────────────

class IActionService {
public:
    virtual ~IActionService() = default;
    [[nodiscard]] virtual domain::runtime::RuntimeAction registerAction(
        const domain::runtime::RuntimeAction& action) = 0;
    [[nodiscard]] virtual domain::runtime::ActionExecution requestAction(
        const domain::runtime::ActionRequest& request) = 0;
    [[nodiscard]] virtual std::optional<domain::runtime::ActionExecution> getActionExecution(
        std::string_view executionId) const = 0;
    [[nodiscard]] virtual std::vector<domain::runtime::ActionExecution> listActionExecutions(
        std::string_view actionId) const = 0;
    [[nodiscard]] virtual domain::runtime::ActionResult confirmAction(
        std::string_view executionId, std::string_view operator_) = 0;
    [[nodiscard]] virtual domain::runtime::ActionResult cancelAction(
        std::string_view executionId, std::string_view operator_) = 0;
};

// ── IAlarmService ──────────────────────────────────────

class IAlarmService {
public:
    virtual ~IAlarmService() = default;
    [[nodiscard]] virtual domain::runtime::AlarmEvent raiseAlarm(
        const domain::runtime::RuntimeAlarm& alarm) = 0;
    [[nodiscard]] virtual domain::runtime::AlarmEvent recoverAlarm(
        std::string_view alarmId, std::string_view operator_) = 0;
    [[nodiscard]] virtual domain::runtime::AlarmEvent acknowledgeAlarm(
        const domain::runtime::AlarmAck& ack) = 0;
    virtual void suppressAlarm(std::string_view alarmId, std::string_view operator_) = 0;
    [[nodiscard]] virtual std::optional<domain::runtime::AlarmState> getAlarmState(
        std::string_view alarmId) const = 0;
    [[nodiscard]] virtual std::vector<domain::runtime::AlarmState> listActiveAlarms() const = 0;
};

// ── ITrendService ──────────────────────────────────────

class ITrendService {
public:
    virtual ~ITrendService() = default;
    [[nodiscard]] virtual domain::runtime::TrendPoint registerTrendPoint(
        const domain::runtime::TrendPoint& point) = 0;
    virtual void appendTrendSample(const domain::runtime::TrendSample& sample) = 0;
    [[nodiscard]] virtual std::vector<domain::runtime::TrendSample> queryRecentSamples(
        std::string_view pointId, int limit) const = 0;
    [[nodiscard]] virtual domain::runtime::TrendSubscription createTrendSubscription(
        const domain::runtime::TrendSubscription& sub) = 0;
    virtual void removeTrendSubscription(std::string_view subscriptionId) = 0;
};

// ── IBindingService ────────────────────────────────────

class IBindingService {
public:
    virtual ~IBindingService() = default;
    [[nodiscard]] virtual domain::runtime::RuntimeBinding registerBinding(
        const domain::runtime::RuntimeBinding& binding) = 0;
    [[nodiscard]] virtual std::optional<domain::runtime::RuntimeBinding> getBinding(
        std::string_view bindingId) const = 0;
    [[nodiscard]] virtual std::vector<domain::runtime::RuntimeBinding> listBindings(
        std::string_view instanceId) const = 0;
    [[nodiscard]] virtual domain::runtime::BindingEvaluation evaluateBinding(
        const domain::runtime::BindingInput& input) = 0;
    virtual void removeBinding(std::string_view bindingId) = 0;
};

}  // namespace huayan::application::runtime
