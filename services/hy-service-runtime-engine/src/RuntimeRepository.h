#pragma once
/// Huayan V0.5.x — 运行引擎仓储（统一管理 实例/状态/规则/动作）。
///
/// `#2836`（裁定 **D68** = 时间基准统一为「秒」；**D69** = 合并孤儿实现的快照/加锁能力后删除孤儿）：
///   1. **时间基准统一为秒**：`nowMs()` → `nowSec()`（原为全仓唯一 live 毫秒 outlier；15 个服务与
///      Qt 侧告警/仪表链路均为秒，D51/片2 适配器亦按秒）。
///   2. **并发安全**：全部公有方法加 `std::mutex` 保护（此前 live 版本**无锁**；能力取自孤儿实现）。
///      ⚠️ 由此本类**不可拷贝/移动**（含 mutex）——请以引用或 `unique_ptr` 持有。
///   3. **状态快照**：新增 `getInstanceState()` / `snapshotState()` / `getSnapshot()`
///      （供 `application::runtime::IStateService` 的 `listStateValues`/`createSnapshot`/`getSnapshot`
///       在片 `b3` 落地；能力与命名对齐原孤儿实现，并**额外持久化快照**以便按 id 取回）。
///   4. 规则表达式解析修复：`trim` 前后空白（原实现只左去空白，导致 `"temp > 100"` 取到 `"temp "`）。

#include <atomic>
#include <chrono>
#include <deque>
#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

/// @brief 运行引擎仓储 — 统一管理实例/状态/规则/动作（全方法互斥保护）
class RuntimeRepository {
public:
    explicit RuntimeRepository(std::filesystem::path instancesRoot,
                               std::filesystem::path contextsRoot)
        : m_instancesRoot(std::move(instancesRoot)),
          m_contextsRoot(std::move(contextsRoot))
    {
        std::filesystem::create_directories(m_instancesRoot);
        std::filesystem::create_directories(m_contextsRoot);
        loadFromDisk();
    }

    RuntimeRepository(const RuntimeRepository&) = delete;
    RuntimeRepository& operator=(const RuntimeRepository&) = delete;

    /// 每实例快照保留上限（`#2836` 片 b3 / D73 Q2=C；FIFO 淘汰）。
    /// 注：必须**在首个使用点之前**声明（MSVC 对类内后置使用的 `static constexpr` 报 C2065）。
    static constexpr std::size_t kMaxSnapshotsPerInstance = 16;

    // ── 实例管理 ──
    domain::runtime::RuntimeInstance loadPackage(const domain::runtime::RuntimeLoadRequest& req) {
        validateId(req.packageId, "packageId");
        std::lock_guard<std::mutex> lock(m_mutex);

        domain::runtime::RuntimeInstance inst;
        inst.instanceId     = makeId("inst");
        inst.packageId      = req.packageId;
        inst.packageVersion = "1.0.0";
        inst.profileId      = req.profileId;
        inst.status         = "loaded";
        inst.createdAt      = nowSec();
        inst.updatedAt      = inst.createdAt;
        m_instances[inst.instanceId] = inst;

        domain::runtime::RuntimeStatus st;
        st.instanceId    = inst.instanceId;
        st.status        = "loaded";
        st.currentState  = "ready";
        st.updatedAt     = inst.createdAt;
        m_statuses[inst.instanceId] = st;

        return inst;
    }

    std::optional<domain::runtime::RuntimeInstance> getInstance(std::string_view id) const {
        validateId(id, "instanceId");
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_instances.find(std::string(id));
        return (it != m_instances.end()) ? std::optional{it->second} : std::nullopt;
    }

    std::vector<domain::runtime::RuntimeInstance> listInstances() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::vector<domain::runtime::RuntimeInstance> result;
        for (const auto& [_, v] : m_instances) result.push_back(v);
        return result;
    }

    domain::runtime::RuntimeStatus getStatus(std::string_view instanceId) const {
        validateId(instanceId, "instanceId");
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_statuses.find(std::string(instanceId));
        if (it != m_statuses.end()) return it->second;
        return domain::runtime::RuntimeStatus{std::string(instanceId)};
    }

    bool stopInstance(std::string_view instanceId) {
        validateId(instanceId, "instanceId");
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_instances.find(std::string(instanceId));
        if (it == m_instances.end()) return false;
        it->second.status    = "stopped";
        it->second.updatedAt = nowSec();

        auto stIt = m_statuses.find(std::string(instanceId));
        if (stIt != m_statuses.end()) {
            stIt->second.status    = "stopped";
            stIt->second.updatedAt = it->second.updatedAt;
        }
        return true;
    }

    bool unloadInstance(std::string_view instanceId) {
        validateId(instanceId, "instanceId");
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_instances.find(std::string(instanceId));
        if (it == m_instances.end()) return false;
        it->second.status    = "unloaded";
        it->second.updatedAt = nowSec();

        auto stIt = m_statuses.find(std::string(instanceId));
        if (stIt != m_statuses.end()) {
            stIt->second.status    = "unloaded";
            stIt->second.updatedAt = it->second.updatedAt;
        }
        return true;
    }

    // ── 状态操作 ──
    void setStateValue(const domain::runtime::RuntimeStateValue& val) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_stateTable[stateKey(val.instanceId, val.name)] = val;
    }

    std::optional<domain::runtime::RuntimeStateValue> getStateValue(
        std::string_view instanceId, std::string_view name) const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_stateTable.find(stateKey(instanceId, name));
        return (it != m_stateTable.end()) ? std::optional{it->second} : std::nullopt;
    }

    /// 某实例的全部状态值（按 `instanceId/name` 前缀扫描）。
    /// `#2836`（D69 合并自孤儿实现；供片 `b3` 的 `IStateService::listStateValues` 落地）。
    std::vector<domain::runtime::RuntimeStateValue> getInstanceState(
        std::string_view instanceId) const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::vector<domain::runtime::RuntimeStateValue> result;
        for (const auto& [k, v] : m_stateTable) {
            if (k.compare(0, instanceId.size(), instanceId) == 0) result.push_back(v);
        }
        return result;
    }

    /// 生成并**保存**某实例的状态快照（`createdAt` = 秒基准）。
    /// 与孤儿实现相比：本实现额外把快照存入 `m_snapshots`，使 `getSnapshot(id)` 可回取（服务片 `b3`）。
    /// **容量上限**（`#2836` 片 b3，裁定 D73 Q2=C）：每实例最多保留 `kMaxSnapshotsPerInstance` 份，
    /// 超出按**插入顺序**淘汰最旧（此前 `m_snapshots` 无上限，属 D69 登记的已知限制）。
    domain::runtime::RuntimeStateSnapshot snapshotState(std::string_view instanceId) {
        std::lock_guard<std::mutex> lock(m_mutex);
        domain::runtime::RuntimeStateSnapshot snap;
        snap.snapshotId = makeId("snap");
        snap.instanceId = std::string(instanceId);
        snap.createdAt  = nowSec();
        for (const auto& [k, v] : m_stateTable) {
            if (k.compare(0, instanceId.size(), instanceId) == 0) snap.values.push_back(v);
        }
        m_snapshots[snap.snapshotId] = snap;

        auto& order = m_snapshotOrder[snap.instanceId];
        order.push_back(snap.snapshotId);
        while (order.size() > kMaxSnapshotsPerInstance) {
            m_snapshots.erase(order.front());
            order.pop_front();
        }
        return snap;
    }

    std::optional<domain::runtime::RuntimeStateSnapshot> getSnapshot(
        std::string_view snapshotId) const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_snapshots.find(std::string(snapshotId));
        return (it != m_snapshots.end()) ? std::optional{it->second} : std::nullopt;
    }

    // ── 状态订阅（注册表式；`#2836` 片 b3 / D73 Q3=A：**只登记、不投递**）──
    //
    // 设计取舍（D73 Q3=A 明确选择）：仓储**不**保存回调、**不**创建线程、**不**主动推送；
    // 订阅只是一条"谁关心哪些值"的登记记录，取值仍由调用方经
    // `getStateValue`/`getInstanceState` 拉取。理由：仓储**全方法持同一把锁**，
    // 任何"持锁回调"都会引入自锁/重入风险；且投递语义（线程、背压、关闭顺序）
    // 属应用层/架构口径，不应下沉到 infrastructure。
    domain::runtime::StateSubscription createSubscription(
        const domain::runtime::StateSubscription& subscription)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        domain::runtime::StateSubscription sub = subscription;
        if (sub.subscriptionId.empty()) sub.subscriptionId = makeId("subs");
        if (sub.status.empty()) sub.status = "active";
        sub.createdAt = nowSec();
        m_subscriptions[sub.subscriptionId] = sub;
        return sub;
    }

    /// 注销订阅；不存在 ⇒ `false`（调用方端口签名为 `void`，将忽略该结果）。
    bool removeSubscription(std::string_view subscriptionId) {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_subscriptions.erase(std::string(subscriptionId)) > 0;
    }

    std::optional<domain::runtime::StateSubscription> getSubscription(
        std::string_view subscriptionId) const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_subscriptions.find(std::string(subscriptionId));
        return (it != m_subscriptions.end()) ? std::optional{it->second} : std::nullopt;
    }

    /// 列出订阅；`instanceId` 为空 ⇒ 全部。
    std::vector<domain::runtime::StateSubscription> listSubscriptions(
        std::string_view instanceId = "") const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::vector<domain::runtime::StateSubscription> result;
        for (const auto& [_, s] : m_subscriptions) {
            if (instanceId.empty() || s.instanceId == instanceId) result.push_back(s);
        }
        return result;
    }

    // ── 规则 ──
    void registerRule(const domain::runtime::RuntimeRule& rule) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_rules[rule.ruleId] = rule;
    }

    std::optional<domain::runtime::RuntimeRule> getRule(std::string_view ruleId) const {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_rules.find(std::string(ruleId));
        return (it != m_rules.end()) ? std::optional{it->second} : std::nullopt;
    }

    std::vector<domain::runtime::RuntimeRule> listRules() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::vector<domain::runtime::RuntimeRule> result;
        for (const auto& [_, v] : m_rules) result.push_back(v);
        return result;
    }

    /// 设置规则状态（`active` / `disabled`）；规则不存在 ⇒ `false`（no-op）。
    /// `#2836` 片 `b1`：为 `application::runtime::IRuleService::enableRule/disableRule` 提供落地点。
    bool setRuleStatus(std::string_view ruleId, std::string_view status) {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_rules.find(std::string(ruleId));
        if (it == m_rules.end()) return false;
        it->second.status    = std::string(status);
        it->second.updatedAt = nowSec();
        return true;
    }

    domain::runtime::RuleEvaluationResult evaluateRule(
        const domain::runtime::RuleEvaluationRequest& req)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        domain::runtime::RuleEvaluationResult result;
        result.evaluationId = makeId("eval");
        result.ruleId       = req.ruleId;
        result.evaluatedAt  = nowSec();

        auto ruleIt = m_rules.find(req.ruleId);
        if (ruleIt == m_rules.end()) {
            result.errors.push_back("rule not found: " + req.ruleId);
            return result;
        }
        const auto& rule = ruleIt->second;
        result.passed = evaluateExpression(rule.expression, req.inputs, result.errors);
        if (result.passed) result.output = rule.outputAction;
        ++m_ruleEvalCount;
        return result;
    }

    // ── 动作 ──
    void registerAction(const domain::runtime::RuntimeAction& action) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_actions[action.actionId] = action;
    }

    std::optional<domain::runtime::RuntimeAction> getAction(std::string_view actionId) const {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_actions.find(std::string(actionId));
        return (it != m_actions.end()) ? std::optional{it->second} : std::nullopt;
    }

    /// 执行动作请求；返回新建的执行体（`#2836` 片 b2：原返回 `void`，端口
    /// `IActionService::requestAction → ActionExecution` 需要执行体 ⇒ 改为返回值，调用方忽略亦兼容）。
    domain::runtime::ActionExecution executeAction(const domain::runtime::ActionRequest& req) {
        std::lock_guard<std::mutex> lock(m_mutex);
        domain::runtime::ActionExecution exec;
        exec.executionId = makeId("aex");
        exec.actionId    = req.actionId;
        exec.status      = "succeeded";
        exec.result      = "ok";
        exec.requestedBy = req.requestedBy;
        exec.createdAt   = nowSec();
        exec.finishedAt  = exec.createdAt;
        m_executions[exec.executionId] = exec;
        ++m_actionExecCount;
        return exec;
    }

    std::optional<domain::runtime::ActionExecution> getExecution(
        std::string_view executionId) const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_executions.find(std::string(executionId));
        return (it != m_executions.end()) ? std::optional{it->second} : std::nullopt;
    }

    /// 按 `actionId` 列出执行体；`actionId` 为空 ⇒ 返回全部（与 `listActiveAlarms("")` 同约定）。
    std::vector<domain::runtime::ActionExecution> listExecutions(
        std::string_view actionId = "") const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::vector<domain::runtime::ActionExecution> result;
        for (const auto& [_, exec] : m_executions) {
            if (actionId.empty() || exec.actionId == actionId) result.push_back(exec);
        }
        return result;
    }

    /// 确认执行体 —— `pending`/`executing` ⇒ 置 `succeeded`（并写 `finishedAt`）；
    /// 已是 `succeeded` ⇒ 幂等成功；`cancelled`/`failed`/`timedout` ⇒ 拒绝；未知 id ⇒ 失败。
    /// 端口 `IActionService::confirmAction` 的 `operator_` 在核心模型中**无落地位点**（D65 登记有损）。
    domain::runtime::ActionResult confirmExecution(std::string_view executionId) {
        std::lock_guard<std::mutex> lock(m_mutex);
        domain::runtime::ActionResult result;
        result.executionId = std::string(executionId);
        auto it = m_executions.find(std::string(executionId));
        if (it == m_executions.end()) {
            result.success = false;
            result.message = "execution not found";
            return result;
        }
        auto& exec = it->second;
        if (exec.status == "succeeded") {
            result.success = true;
            result.message = "already completed";
            return result;
        }
        if (exec.status == "cancelled" || exec.status == "failed" || exec.status == "timedout") {
            result.success = false;
            result.message = "cannot confirm execution in status: " + exec.status;
            return result;
        }
        exec.status     = "succeeded";
        exec.finishedAt = nowSec();
        result.success  = true;
        result.message  = "confirmed";
        return result;
    }

    /// 取消执行体 —— `pending`/`executing` ⇒ 置 `cancelled`（并写 `finishedAt`）；
    /// 已 `cancelled` ⇒ 幂等成功；`succeeded`/`failed`/`timedout` ⇒ 拒绝；未知 id ⇒ 失败。
    /// 同样**不落地**操作者（D65 登记有损）。
    domain::runtime::ActionResult cancelExecution(std::string_view executionId) {
        std::lock_guard<std::mutex> lock(m_mutex);
        domain::runtime::ActionResult result;
        result.executionId = std::string(executionId);
        auto it = m_executions.find(std::string(executionId));
        if (it == m_executions.end()) {
            result.success = false;
            result.message = "execution not found";
            return result;
        }
        auto& exec = it->second;
        if (exec.status == "cancelled") {
            result.success = true;
            result.message = "already cancelled";
            return result;
        }
        if (exec.status == "succeeded" || exec.status == "failed" || exec.status == "timedout") {
            result.success = false;
            result.message = "cannot cancel execution in status: " + exec.status;
            return result;
        }
        exec.status     = "cancelled";
        exec.finishedAt = nowSec();
        result.success  = true;
        result.message  = "cancelled";
        return result;
    }

    static std::string makeId(std::string_view prefix) {
        static std::atomic<std::int64_t> s_counter{0};
        auto n = ++s_counter;
        auto t = nowSec();
        return std::string(prefix) + "_" + std::to_string(t) + "_" + std::to_string(n);
    }

private:
    static std::string stateKey(std::string_view instanceId, std::string_view name) {
        std::string key;
        key.reserve(instanceId.size() + name.size() + 2);
        key.append(instanceId).append("/").append(name);
        return key;
    }

    /// 秒基准 epoch（`#2836` D68：全仓统一为秒；原 `nowMs()` 已移除）。
    static int64_t nowSec() {
        return static_cast<int64_t>(
            std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count());
    }

    static bool evaluateExpression(
        std::string_view expr,
        const std::map<std::string, std::string>& inputs,
        std::vector<std::string>& errors)
    {
        // 支持 "var op value" 格式，op: > < >= <= == !=
        std::string e(expr);
        // 去除前后空白（`#2836` 片 b1 修复：原实现只有 `trimLeft`，导致 `"temp > 100"` 这类
        // 自然写法取到的变量名带尾随空格 ⇒ `inputs.find("temp ")` 必然失败并报
        // "variable not found: temp "。该处注释本就声明"去除前后空白"，属实现遗漏。）
        auto trim = [](std::string& s) {
            s.erase(0, s.find_first_not_of(" \t\n\r"));
            if (s.empty()) return;
            s.erase(s.find_last_not_of(" \t\n\r") + 1);
        };
        trim(e);
        if (e.empty()) { errors.push_back("empty expression"); return false; }

        // 按优先级匹配双字符运算符
        struct { std::string_view raw; std::string_view op; } ops[] = {
            {">=",">="}, {"<=","<="}, {"!=","!="}, {"==","=="}, {">",">"}, {"<","<"}
        };
        for (const auto& o : ops) {
            auto pos = e.find(o.raw);
            if (pos == std::string::npos) continue;
            std::string var  = e.substr(0, pos);
            std::string valStr = e.substr(pos + o.raw.size());
            trim(var);
            trim(valStr);
            try {
                double threshold = std::stod(valStr);
                auto it = inputs.find(var);
                if (it == inputs.end()) {
                    errors.push_back("variable not found: " + var);
                    return false;
                }
                double actual = std::stod(it->second);
                if      (o.op == ">=") return actual >= threshold;
                else if (o.op == "<=") return actual <= threshold;
                else if (o.op == "!=") return actual != threshold;
                else if (o.op == "==") return actual == threshold;
                else if (o.op == ">")  return actual >  threshold;
                else if (o.op == "<")  return actual <  threshold;
            } catch (const std::exception& ex) {
                errors.push_back(std::string("evaluate error: ") + ex.what());
                return false;
            }
        }
        errors.push_back("no operator found in expression: " + std::string(expr));
        return false;
    }

    void loadFromDisk() {
        m_instances.clear();
        m_statuses.clear();
        m_stateTable.clear();
        m_snapshots.clear();
        m_snapshotOrder.clear();
        m_subscriptions.clear();
        m_rules.clear();
        m_actions.clear();
        m_executions.clear();
    }

    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/')  != std::string::npos) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR: ") + label + " must not contain '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR: ") + label + " must not contain '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR: ") + label + " must not contain '..'");
    }

    std::filesystem::path m_instancesRoot;
    std::filesystem::path m_contextsRoot;

    mutable std::mutex m_mutex;

    std::unordered_map<std::string, domain::runtime::RuntimeInstance> m_instances;
    std::unordered_map<std::string, domain::runtime::RuntimeStatus>   m_statuses;
    std::unordered_map<std::string, domain::runtime::RuntimeStateValue> m_stateTable;
    std::unordered_map<std::string, domain::runtime::RuntimeStateSnapshot> m_snapshots;
    /// 每实例快照 id 的**插入顺序**（用于 FIFO 淘汰；见 `kMaxSnapshotsPerInstance`）。
    std::unordered_map<std::string, std::deque<std::string>> m_snapshotOrder;
    std::unordered_map<std::string, domain::runtime::StateSubscription> m_subscriptions;
    std::unordered_map<std::string, domain::runtime::RuntimeRule>     m_rules;
    std::unordered_map<std::string, domain::runtime::RuntimeAction>   m_actions;
    std::unordered_map<std::string, domain::runtime::ActionExecution> m_executions;

    int64_t m_ruleEvalCount{0};
    int64_t m_actionExecCount{0};
};

}  // namespace huayan::infrastructure::runtime
