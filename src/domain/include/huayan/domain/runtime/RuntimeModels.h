#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>

namespace huayan::domain::runtime {

// ═══════════════════════════════════════════════════════════════════
//  Engine — 运行引擎
// ═══════════════════════════════════════════════════════════════════

struct RuntimePackageRef {
    std::string packageId;
    std::string packageVersion;
};

struct RuntimeInstance {
    std::string instanceId;
    std::string packageId;
    std::string packageVersion;
    std::string status;           /// loaded | running | stopped | error | unloaded
    std::string profileId;
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
};

struct RuntimeContext {
    std::string contextId;
    std::string instanceId;
    std::map<std::string, std::string> properties;
    std::int64_t updatedAt{0};
};

struct RuntimeLoadRequest {
    std::string packageId;
    std::string profileId;
    std::string requestedBy;
};

struct RuntimeLoadResult {
    std::string instanceId;
    bool success{false};
    std::string message;
};

struct RuntimeStatus {
    std::string instanceId;
    std::string status;
    std::string currentState;
    int activeCount{0};
    std::int64_t updatedAt{0};
};

// ═══════════════════════════════════════════════════════════════════
//  State — 运行状态
// ═══════════════════════════════════════════════════════════════════

struct StateQuality {
    bool good{true};
    bool uncertain{false};
    bool bad{false};
    std::string detail;
};

struct RuntimeStateValue {
    std::string valueId;
    std::string instanceId;
    std::string name;
    std::string value;
    StateQuality quality;
    std::int64_t timestamp{0};
};

struct RuntimeStateSnapshot {
    std::string snapshotId;
    std::string instanceId;
    std::vector<RuntimeStateValue> values;
    std::int64_t createdAt{0};
};

struct StateSubscription {
    std::string subscriptionId;
    std::string instanceId;
    std::vector<std::string> valueNames;
    std::string callback;
    std::string status{"active"};
    std::int64_t createdAt{0};
};

// ═══════════════════════════════════════════════════════════════════
//  Rule — 运行规则
// ═══════════════════════════════════════════════════════════════════

struct RuntimeRule {
    std::string ruleId;
    std::string ruleName;
    std::string expression;
    std::string outputAction;
    std::string status{"active"};
    std::string createdBy;
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
};

struct RuleEvaluationRequest {
    std::string ruleId;
    std::map<std::string, std::string> inputs;
    std::string requestedBy;
};

struct RuleEvaluationResult {
    std::string evaluationId;
    std::string ruleId;
    bool passed{false};
    std::string output;
    std::vector<std::string> errors;
    std::int64_t evaluatedAt{0};
};

struct RuleStatus {
    std::string ruleId;
    std::string status;
    int evaluationCount{0};
    std::int64_t updatedAt{0};
};

// ═══════════════════════════════════════════════════════════════════
//  Action — 动作执行
// ═══════════════════════════════════════════════════════════════════

struct RuntimeAction {
    std::string actionId;
    std::string actionName;
    std::map<std::string, std::string> params;
    std::string status{"active"};
    std::string createdBy;
    std::int64_t createdAt{0};
};

struct ActionRequest {
    std::string actionId;
    std::map<std::string, std::string> params;
    std::string requestedBy;
    std::string reason;
};

struct ActionExecution {
    std::string executionId;
    std::string actionId;
    std::string status;           /// pending | executing | succeeded | failed | cancelled | timedout
    std::string result;
    std::string errorCode;
    std::string requestedBy;
    std::int64_t createdAt{0};
    std::int64_t finishedAt{0};
};

struct ActionResult {
    std::string executionId;
    bool success{false};
    std::string message;
};

struct ActionStatus {
    std::string actionId;
    std::string status;
    int totalExecutions{0};
    int failedExecutions{0};
};

// ═══════════════════════════════════════════════════════════════════
//  Alarm — 告警
// ═══════════════════════════════════════════════════════════════════

enum class AlarmSeverity { info, warning, error, critical };

struct RuntimeAlarm {
    std::string alarmId;
    std::string alarmName;
    std::string instanceId;
    std::string source;
    std::string message;
    AlarmSeverity severity{AlarmSeverity::warning};
    std::int64_t createdAt{0};
};

struct AlarmEvent {
    std::string eventId;
    std::string alarmId;
    std::string eventType;        /// raised | recovered | acknowledged | suppressed
    std::string m_operator;
    std::int64_t createdAt{0};
};

struct AlarmState {
    std::string alarmId;
    bool active{false};
    bool acknowledged{false};
    bool suppressed{false};
    std::string severity;
    std::int64_t lastEventAt{0};
};

struct AlarmAck {
    std::string alarmId;
    std::string acknowledgedBy;
    std::string comment;
    std::int64_t acknowledgedAt{0};
};

// ═══════════════════════════════════════════════════════════════════
//  Trend — 实时趋势
// ═══════════════════════════════════════════════════════════════════

struct TrendPoint {
    std::string pointId;
    std::string name;
    std::string instanceId;
    std::string unit;
    int maxSamples{1000};
    std::int64_t createdAt{0};
};

struct TrendSample {
    std::string pointId;
    double value{0.0};
    std::int64_t timestamp{0};
};

struct TrendSeries {
    std::string pointId;
    std::vector<TrendSample> samples;
};

struct TrendSubscription {
    std::string subscriptionId;
    std::string pointId;
    std::string callbackInfo;
    std::string status{"active"};
    std::int64_t createdAt{0};
};

// ═══════════════════════════════════════════════════════════════════
//  Binding — 运行绑定
// ═══════════════════════════════════════════════════════════════════

struct RuntimeBinding {
    std::string bindingId;
    std::string bindingName;
    std::string instanceId;
    std::string inputExpression;
    std::string outputProperty;
    std::string outputType;       /// text | color | visible | state | animation
    std::string status{"active"};
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
};

struct BindingInput {
    std::string bindingId;
    std::map<std::string, std::string> stateValues;
};

struct BindingOutput {
    std::string bindingId;
    std::string property;
    std::string value;
    bool success{false};
};

struct BindingEvaluation {
    std::string evaluationId;
    std::string bindingId;
    bool success{false};
    std::string outputValue;
    std::vector<std::string> errors;
    std::int64_t evaluatedAt{0};
};

}  // namespace huayan::domain::runtime
