/// `#2836` 片 `b1` — 应用层端口适配器测试（`IEngineService` + `IRuleService`）。
///
/// 覆盖：
///   ① 端口契约确实被实现（经**基类引用**多态调用，而非直接调具体类）；
///   ② 实例生命周期：load → get → list → status → unload（含未知 id / 非法 id）；
///   ③ 规则生命周期：register → get → list → evaluate（真值 / 假值 / 规则不存在）→ disable → enable；
///   ④ 错误语义转换：仓储抛错 ⇒ 端口以 `RuntimeLoadResult{success=false, message=…}` 表达（不外泄异常）；
///   ⑤ 有损点登记（D65）：`unloadRuntimeInstance.requestedBy` 无落地位点 —— 本用例只断言"不因该参数失败"。

#include "RuntimePortService.h"

#include <huayan/domain/runtime/RuntimeModels.h>

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using huayan::domain::runtime::ActionExecution;
using huayan::domain::runtime::ActionRequest;
using huayan::domain::runtime::ActionResult;
using huayan::domain::runtime::RuleEvaluationRequest;
using huayan::domain::runtime::RuntimeAction;
using huayan::domain::runtime::RuntimeLoadRequest;
using huayan::domain::runtime::RuntimeRule;
using huayan::domain::runtime::RuntimeStateValue;
using huayan::domain::runtime::StateSubscription;
using huayan::infrastructure::runtime::RuntimePortService;
using huayan::infrastructure::runtime::RuntimeRepository;

static int passed = 0, failed = 0;
#define CHECK(c, m) do { if(c)++passed; else{++failed;std::cerr<<"FAIL:"<<m<<std::endl;} } while(0)

namespace {

RuntimeRule makeRule(const std::string& id, const std::string& expr)
{
    RuntimeRule rule;
    rule.ruleId = id;
    rule.ruleName = "temperature guard";
    rule.expression = expr;              // 仓储支持 "var op value"
    rule.outputAction = "alarm.high";
    rule.createdBy = "unit-test";
    return rule;
}

}  // namespace

int main()
{
    // 注（#2836 D69）：仓储已加互斥量保护 ⇒ **不可拷贝/移动**，直接就地构造。
    RuntimeRepository repo("./_test_runtime_port_instances", "./_test_runtime_port_contexts");
    RuntimePortService impl(repo);

    // ① 经基类引用调用 —— 证明端口契约（而非仅具体类）可用
    huayan::application::runtime::IEngineService& engine = impl;
    huayan::application::runtime::IRuleService& rules = impl;

    // ── ② 实例生命周期 ────────────────────────────────────────────
    RuntimeLoadRequest req;
    req.packageId = "pkg.reactor.v1";
    req.profileId = "default";
    req.requestedBy = "operator0";

    const auto loaded = engine.loadRuntimePackage(req);
    CHECK(loaded.success, "load: success");
    CHECK(!loaded.instanceId.empty(), "load: instance id generated");
    CHECK(loaded.message == "loaded", "load: message");

    const auto inst = engine.getRuntimeInstance(loaded.instanceId);
    CHECK(inst.has_value(), "get: instance exists");
    CHECK(inst->packageId == "pkg.reactor.v1", "get: package id round-trip");
    CHECK(inst->profileId == "default", "get: profile id round-trip");
    CHECK(inst->status == "loaded", "get: initial status is loaded");

    CHECK(engine.listRuntimeInstances().size() == 1, "list: one instance");

    const auto status = engine.getRuntimeStatus(loaded.instanceId);
    CHECK(status.instanceId == loaded.instanceId, "status: instance id");
    CHECK(status.status == "loaded", "status: loaded");
    CHECK(status.currentState == "ready", "status: ready");

    // ④ 未知 id ⇒ 失败结果（不抛错）
    const auto unloadUnknown = engine.unloadRuntimeInstance("no-such-instance", "operator1");
    CHECK(!unloadUnknown.success, "unload unknown: success=false");
    CHECK(unloadUnknown.message == "instance not found", "unload unknown: message");

    // ④ 非法 id（空串）⇒ 仓储 validateId 抛错 ⇒ 端口转换为失败结果
    const auto unloadInvalid = engine.unloadRuntimeInstance("", "operator1");
    CHECK(!unloadInvalid.success, "unload invalid: success=false");
    CHECK(unloadInvalid.message.find("ENGINE_PARAM_ERROR") != std::string::npos,
          "unload invalid: repo error surfaced in message");

    // ④ 查询非法 id ⇒ nullopt（不外泄异常）
    CHECK(!engine.getRuntimeInstance("").has_value(), "get invalid: nullopt");

    // ⑤ 有损点（D65）：requestedBy 无落地位点 —— 仅要求不因该参数失败
    const auto unloaded = engine.unloadRuntimeInstance(loaded.instanceId, "operator2");
    CHECK(unloaded.success, "unload: success");
    // 实证行为：`unloadInstance` 只把实例状态置为 `unloaded`，**不删除实例** ⇒ 可重复调用且仍返回成功
    // （已登记的既有语义；如需"卸载即删除"须由仓储语义变更决定，不在本载体范围）。
    CHECK(engine.unloadRuntimeInstance(loaded.instanceId, "operator3").success,
          "unload twice: idempotent success (instance is not deleted)");

    // ── ③ 规则生命周期 ────────────────────────────────────────────
    const RuntimeRule registered = rules.registerRule(makeRule("rule.temp.high", "temp > 100"));
    CHECK(registered.ruleId == "rule.temp.high", "register: rule id round-trip");
    CHECK(rules.listRules().size() == 1, "list rules: one");

    const auto fetched = rules.getRule("rule.temp.high");
    CHECK(fetched.has_value(), "get rule: exists");
    CHECK(fetched->expression == "temp > 100", "get rule: expression round-trip");

    RuleEvaluationRequest passReq;
    passReq.ruleId = "rule.temp.high";
    passReq.inputs["temp"] = "120";
    passReq.requestedBy = "operator0";
    // 含空格的表达式（`"temp > 100"`）：本载体修复了仓储 `evaluateExpression` 的**尾随空格**遗漏
    // （原实现只 trimLeft ⇒ 变量名取成 "temp " 而查不到）。
    const auto passResult = rules.evaluateRule(passReq);
    CHECK(passResult.passed, "evaluate: '120 > 100' passes (spaced expression). errors=" +
                                 (passResult.errors.empty() ? std::string("-")
                                                            : passResult.errors.front()));
    CHECK(passResult.output == "alarm.high", "evaluate: output action emitted");
    CHECK(passResult.errors.empty(), "evaluate: no errors on pass");

    // 紧凑写法同样成立（回归锁定两种写法）
    RuntimeRule compact = makeRule("rule.temp.compact", "temp>100");
    rules.registerRule(compact);
    RuleEvaluationRequest compactReq;
    compactReq.ruleId = compact.ruleId;
    compactReq.inputs["temp"] = "120";
    CHECK(rules.evaluateRule(compactReq).passed, "evaluate: compact 'temp>100' passes");

    RuleEvaluationRequest failReq = passReq;
    failReq.inputs["temp"] = "90";
    const auto failResult = rules.evaluateRule(failReq);
    CHECK(!failResult.passed, "evaluate: 90 > 100 does not pass");
    CHECK(failResult.errors.empty(), "evaluate: no errors on fail");

    RuleEvaluationRequest missingReq;
    missingReq.ruleId = "rule.does.not.exist";
    const auto missingResult = rules.evaluateRule(missingReq);
    CHECK(!missingResult.passed, "evaluate missing rule: not passed");
    CHECK(!missingResult.errors.empty(), "evaluate missing rule: error recorded");

    rules.disableRule("rule.temp.high");
    const auto disabled = rules.getRule("rule.temp.high");
    CHECK(disabled.has_value() && disabled->status == "disabled", "disable: status=disabled");
    rules.enableRule("rule.temp.high");
    const auto enabled = rules.getRule("rule.temp.high");
    CHECK(enabled.has_value() && enabled->status == "active", "enable: status=active");

    // 有损点 3：未知规则启停为 no-op（不抛错、不新增）
    rules.disableRule("rule.unknown");
    CHECK(rules.listRules().size() == 2, "disable unknown: no-op (rule count unchanged)");

    // 端口无失败通道 ⇒ 空 ruleId 抛 std::invalid_argument
    bool threw = false;
    try {
        (void)rules.registerRule(makeRule("", "temp > 0"));
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw, "register empty rule id: throws invalid_argument");

    // ── ⑥ 动作端口（片 b2）────────────────────────────────────────
    huayan::application::runtime::IActionService& actions = impl;

    RuntimeAction act;
    act.actionId = "act.pump.start";
    act.actionName = "start pump";
    act.params["speed"] = "50";
    act.createdBy = "unit-test";
    const RuntimeAction registeredAct = actions.registerAction(act);
    CHECK(registeredAct.actionId == "act.pump.start", "register action: id round-trip");

    ActionRequest actReq;
    actReq.actionId = act.actionId;
    actReq.requestedBy = "operator0";
    actReq.reason = "startup";
    const ActionExecution exec = actions.requestAction(actReq);
    CHECK(!exec.executionId.empty(), "request action: execution id generated");
    // 实证行为：仓储 `executeAction` 同步完成（status 直接为 succeeded）
    CHECK(exec.status == "succeeded", "request action: synchronous success (repo semantics)");
    CHECK(actions.getActionExecution(exec.executionId).has_value(), "get execution: exists");
    CHECK(actions.listActionExecutions(act.actionId).size() == 1, "list executions by action: one");
    CHECK(actions.listActionExecutions("act.unknown").empty(), "list executions by unknown action: empty");
    CHECK(actions.listActionExecutions("").size() == 1, "list executions with empty filter: all");

    // 确认：已 succeeded ⇒ 幂等成功；取消：已 succeeded ⇒ 拒绝
    CHECK(actions.confirmAction(exec.executionId, "operator1").success,
          "confirm succeeded execution: idempotent success");
    const ActionResult cancelAfterSuccess = actions.cancelAction(exec.executionId, "operator2");
    CHECK(!cancelAfterSuccess.success, "cancel succeeded execution: rejected");
    CHECK(cancelAfterSuccess.message.find("cannot cancel") != std::string::npos,
          "cancel: reason message");

    // 未知执行体 ⇒ 失败结果（不外泄异常）
    const ActionResult unknownConfirm = actions.confirmAction("no-such-exec", "operator3");
    CHECK(!unknownConfirm.success, "confirm unknown execution: failure");
    CHECK(unknownConfirm.message == "execution not found", "confirm unknown: message");

    // 端口无失败通道 ⇒ 空 id 抛 std::invalid_argument
    bool threwRegister = false;
    try {
        (void)actions.registerAction(RuntimeAction{});
    } catch (const std::invalid_argument&) {
        threwRegister = true;
    }
    CHECK(threwRegister, "register action with empty id: throws invalid_argument");

    bool threwRequest = false;
    try {
        (void)actions.requestAction(ActionRequest{});
    } catch (const std::invalid_argument&) {
        threwRequest = true;
    }
    CHECK(threwRequest, "request action with empty id: throws invalid_argument");

    // ── ⑦ 状态与快照（#2836 D69：合并自孤儿实现的能力；服务片 b3）────
    const std::string instId = loaded.instanceId;
    RuntimeStateValue v1;
    v1.instanceId = instId;
    v1.name = "temp";
    v1.value = "95";
    repo.setStateValue(v1);
    RuntimeStateValue v2 = v1;
    v2.name = "pressure";
    v2.value = "3";
    repo.setStateValue(v2);

    CHECK(repo.getInstanceState(instId).size() == 2, "state: prefix scan finds instance values");
    CHECK(repo.getInstanceState("other-instance").empty(), "state: other instance empty");

    const auto snap = repo.snapshotState(instId);
    CHECK(!snap.snapshotId.empty(), "snapshot: id generated");
    CHECK(snap.values.size() == 2, "snapshot: captured both values");
    CHECK(snap.createdAt > 0, "snapshot: createdAt stamped (seconds epoch)");
    const auto fetchedSnap = repo.getSnapshot(snap.snapshotId);
    CHECK(fetchedSnap.has_value(), "snapshot: retrievable by id (本实现的新增能力)");
    CHECK(!repo.getSnapshot("no-such-snapshot").has_value(), "snapshot: unknown id ⇒ nullopt");

    // ── ⑧ 状态端口（片 b3；裁定 D73：Q1=A 复合 id / Q2=C 快照上限 / Q3=A 订阅只登记）──
    huayan::application::runtime::IStateService& state = impl;

    RuntimeStateValue pv;
    pv.instanceId = instId;
    pv.name = "flow";
    pv.value = "42";
    pv.valueId = "ignored-by-repo";  // 有损点 6：仓储忽略 valueId（按键 instanceId/name 存值）
    state.putStateValue(pv);

    const auto byComposite = state.getStateValue(instId + "/flow");
    CHECK(byComposite.has_value() && byComposite->value == "42",
          "state port: get by '<instanceId>/<name>'");
    CHECK(!state.getStateValue("flow").has_value(), "state port: no '/' ⇒ nullopt");
    CHECK(!state.getStateValue("/flow").has_value(), "state port: empty instanceId ⇒ nullopt");
    CHECK(!state.getStateValue(instId + "/").has_value(), "state port: empty name ⇒ nullopt");
    CHECK(state.listStateValues(instId).size() == 3, "state port: listStateValues sees new value");

    const auto portSnap = state.createSnapshot(instId);
    CHECK(!portSnap.snapshotId.empty(), "state port: snapshot created");
    CHECK(state.getSnapshot(portSnap.snapshotId).has_value(), "state port: snapshot retrievable");

    // Q2=C：每实例上限 16 份（FIFO）⇒ 再建 20 份后，最早的 portSnap 必被淘汰
    for (int i = 0; i < 20; ++i) {
        (void)state.createSnapshot(instId);
    }
    CHECK(!state.getSnapshot(portSnap.snapshotId).has_value(),
          "state port: oldest snapshot evicted (kMaxSnapshotsPerInstance)");

    // Q3=A：订阅只登记（无投递/无线程），可注册/回取/列举/注销
    StateSubscription subSpec;
    subSpec.instanceId = instId;
    subSpec.valueNames = {"temp", "pressure"};
    const auto sub = state.createSubscription(subSpec);
    CHECK(!sub.subscriptionId.empty(), "state port: subscription id generated");
    CHECK(sub.status == "active", "state port: subscription active");
    CHECK(sub.valueNames.size() == 2, "state port: valueNames preserved");
    state.removeSubscription(sub.subscriptionId);
    state.removeSubscription("no-such-sub");  // 未知 ⇒ 静默 no-op（端口签名为 void）

    std::cout << "test_RuntimePortService: passed=" << passed << " failed=" << failed << std::endl;
    return failed == 0 ? 0 : 1;
}
