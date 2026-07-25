#include "RuntimeRepository.h"

#include <algorithm>
#include <chrono>
#include <random>
#include <sstream>
#include <stdexcept>

namespace huayan::infrastructure::runtime {

// ═══════════════════════════════════════════════
//  工具
// ═══════════════════════════════════════════════

int64_t RuntimeRepository::nowSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string RuntimeRepository::makeId(std::string_view prefix)
{
    static thread_local std::mt19937 rng(std::random_device{}());
    std::ostringstream oss;
    oss << prefix << "_" << std::hex << rng();
    return oss.str();
}

std::string RuntimeRepository::stateKey(std::string_view instanceId, std::string_view name)
{
    std::string k;
    k.reserve(instanceId.size() + 1 + name.size());
    k.append(instanceId);
    k.push_back('/');
    k.append(name);
    return k;
}

RuntimeRepository::RuntimeRepository(std::filesystem::path storageRoot)
    : m_storageRoot(std::move(storageRoot))
{
    std::filesystem::create_directories(m_storageRoot);
}

// ═══════════════════════════════════════════════
//  实例生命周期
// ═══════════════════════════════════════════════

domain::runtime::RuntimeInstance RuntimeRepository::loadPackage(
    const domain::runtime::RuntimeLoadRequest& req)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto now = nowSec();

    domain::runtime::RuntimeInstance inst;
    inst.instanceId     = makeId("inst");
    inst.packageId      = req.packageId;
    inst.packageVersion = "1.0.0";  // TODO: 从 package 清单读取
    inst.status         = "running";
    inst.profileId      = req.profileId;
    inst.createdAt      = now;
    inst.updatedAt      = now;

    m_instances[inst.instanceId] = inst;
    return inst;
}

std::optional<domain::runtime::RuntimeInstance> RuntimeRepository::getInstance(
    std::string_view instanceId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_instances.find(std::string(instanceId));
    if (it == m_instances.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::runtime::RuntimeInstance> RuntimeRepository::listInstances() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::runtime::RuntimeInstance> result;
    result.reserve(m_instances.size());
    for (const auto& [_, inst] : m_instances) result.push_back(inst);
    return result;
}

domain::runtime::RuntimeStatus RuntimeRepository::getStatus(std::string_view instanceId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    domain::runtime::RuntimeStatus st;
    st.instanceId = std::string(instanceId);

    auto it = m_instances.find(std::string(instanceId));
    if (it != m_instances.end()) {
        st.status       = it->second.status;
        st.updatedAt    = it->second.updatedAt;
        st.currentState = "running";
    } else {
        st.status       = "not_found";
        st.currentState = "unknown";
    }

    // 统计活跃 state 条目
    for (const auto& [k, _] : m_stateTable) {
        if (k.compare(0, instanceId.size(), instanceId) == 0)
            ++st.activeCount;
    }
    st.updatedAt = nowSec();
    return st;
}

bool RuntimeRepository::stopInstance(std::string_view instanceId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_instances.find(std::string(instanceId));
    if (it == m_instances.end()) return false;
    it->second.status = "stopped";
    it->second.updatedAt = nowSec();
    return true;
}

bool RuntimeRepository::unloadInstance(std::string_view instanceId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_instances.erase(std::string(instanceId)) > 0;
}

// ═══════════════════════════════════════════════
//  实时状态
// ═══════════════════════════════════════════════

void RuntimeRepository::setStateValue(const domain::runtime::RuntimeStateValue& val)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_stateTable[stateKey(val.instanceId, val.name)] = val;
}

std::optional<domain::runtime::RuntimeStateValue> RuntimeRepository::getStateValue(
    std::string_view instanceId, std::string_view name) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_stateTable.find(stateKey(instanceId, name));
    if (it == m_stateTable.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::runtime::RuntimeStateValue> RuntimeRepository::getInstanceState(
    std::string_view instanceId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::runtime::RuntimeStateValue> result;
    for (const auto& [k, v] : m_stateTable) {
        if (k.compare(0, instanceId.size(), instanceId) == 0)
            result.push_back(v);
    }
    return result;
}

domain::runtime::RuntimeStateSnapshot RuntimeRepository::snapshotState(
    std::string_view instanceId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    domain::runtime::RuntimeStateSnapshot snap;
    snap.snapshotId = makeId("snap");
    snap.instanceId = std::string(instanceId);
    snap.createdAt  = nowSec();

    for (const auto& [k, v] : m_stateTable) {
        if (k.compare(0, instanceId.size(), instanceId) == 0)
            snap.values.push_back(v);
    }
    return snap;
}

// ═══════════════════════════════════════════════
//  规则评估
// ═══════════════════════════════════════════════

void RuntimeRepository::registerRule(const domain::runtime::RuntimeRule& rule)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_rules[rule.ruleId] = rule;
}

std::optional<domain::runtime::RuntimeRule> RuntimeRepository::getRule(
    std::string_view ruleId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rules.find(std::string(ruleId));
    if (it == m_rules.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::runtime::RuntimeRule> RuntimeRepository::listRules() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::runtime::RuntimeRule> result;
    for (const auto& [_, r] : m_rules) result.push_back(r);
    return result;
}

domain::runtime::RuleEvaluationResult RuntimeRepository::evaluateRule(
    const domain::runtime::RuleEvaluationRequest& req)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    domain::runtime::RuleEvaluationResult result;
    result.evaluationId = makeId("eval");
    result.ruleId       = req.ruleId;
    result.evaluatedAt  = nowSec();

    auto it = m_rules.find(req.ruleId);
    if (it == m_rules.end()) {
        result.passed = false;
        result.errors.push_back("rule not found: " + req.ruleId);
        return result;
    }

    // 简单表达��评估：expression 形如 "a > 0"
    // 当前 MVP 仅支持数值比较（后续引入表达式引擎）
    const auto& expr = it->second.expression;
    try {
        // 将 inputs 代入到 expression 中进行简单的 > < == != 比较
        // expression 格式: "<key> <op> <value>" 例如 "level > 10"
        size_t space1 = expr.find(' ');
        if (space1 == std::string::npos) {
            result.passed = false;
            result.errors.push_back("invalid expression: " + expr);
            return result;
        }
        std::string varName   = expr.substr(0, space1);
        size_t space2 = expr.find(' ', space1 + 1);
        std::string op = expr.substr(space1 + 1, space2 - space1 - 1);
        std::string rhs = expr.substr(space2 + 1);

        auto inputIt = req.inputs.find(varName);
        if (inputIt == req.inputs.end()) {
            result.passed = false;
            result.errors.push_back("missing input: " + varName);
            return result;
        }

        double lhsVal = std::stod(inputIt->second);
        double rhsVal = std::stod(rhs);

        if      (op == ">")  result.passed = (lhsVal >  rhsVal);
        else if (op == "<")  result.passed = (lhsVal <  rhsVal);
        else if (op == ">=") result.passed = (lhsVal >= rhsVal);
        else if (op == "<=") result.passed = (lhsVal <= rhsVal);
        else if (op == "==") result.passed = (lhsVal == rhsVal);
        else if (op == "!=") result.passed = (lhsVal != rhsVal);
        else {
            result.passed = false;
            result.errors.push_back("unknown operator: " + op);
            return result;
        }

        result.output = result.passed ? it->second.outputAction : "";
        ++m_ruleEvalCount[req.ruleId];
    } catch (const std::exception& e) {
        result.passed = false;
        result.errors.push_back(std::string("evaluation error: ") + e.what());
    }

    return result;
}

void RuntimeRepository::updateRuleStatus(std::string_view ruleId, std::string_view status)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rules.find(std::string(ruleId));
    if (it != m_rules.end()) it->second.status = std::string(status);
}

// ═══════════════════════════════════════════════
//  动作执行
// ═══════════════════════════════════════════════

void RuntimeRepository::registerAction(const domain::runtime::RuntimeAction& action)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_actions[action.actionId] = action;
}

std::optional<domain::runtime::RuntimeAction> RuntimeRepository::getAction(
    std::string_view actionId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_actions.find(std::string(actionId));
    if (it == m_actions.end()) return std::nullopt;
    return it->second;
}

domain::runtime::ActionExecution RuntimeRepository::executeAction(
    const domain::runtime::ActionRequest& req)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto now = nowSec();

    domain::runtime::ActionExecution exec;
    exec.executionId = makeId("exec");
    exec.actionId    = req.actionId;
    exec.requestedBy = req.requestedBy;
    exec.createdAt   = now;
    exec.finishedAt  = now;
    exec.status      = "executing";

    auto it = m_actions.find(req.actionId);
    if (it == m_actions.end()) {
        exec.status    = "failed";
        exec.errorCode = "ACTION_NOT_FOUND";
        exec.result    = "action not found: " + req.actionId;
        m_executions[exec.executionId] = exec;
        return exec;
    }

    // MVP: 所有动作执行成功（后续扩展具体动作逻辑）
    exec.status  = "succeeded";
    exec.result  = "action '" + it->second.actionName + "' executed";
    ++m_actionExecCount[req.actionId];

    m_executions[exec.executionId] = exec;
    return exec;
}

std::optional<domain::runtime::ActionExecution> RuntimeRepository::getExecution(
    std::string_view execId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_executions.find(std::string(execId));
    if (it == m_executions.end()) return std::nullopt;
    return it->second;
}

}  // namespace huayan::infrastructure::runtime
