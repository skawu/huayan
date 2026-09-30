#include "RuntimePortService.h"

#include <huayan/domain/runtime/RuntimeModels.h>

#include <iostream>
#include <stdexcept>
#include <string>

using namespace huayan::domain::runtime;
using huayan::infrastructure::runtime::RuntimePortService;
using huayan::infrastructure::runtime::RuntimeRepository;

static int passed = 0, failed = 0;
#define CHECK(c, m) do { if (c) ++passed; else { ++failed; std::cerr << "FAIL: " << m << '\n'; } } while (0)

namespace {
RuntimeRule makeRule(const std::string& id, const std::string& expr)
{
    RuntimeRule rule;
    rule.ruleId = id;
    rule.ruleName = "temperature guard";
    rule.expression = expr;
    rule.outputAction = "alarm.high";
    rule.createdBy = "unit-test";
    return rule;
}
} // namespace

int main()
{
    RuntimeRepository repo("./_test_runtime_port_instances", "./_test_runtime_port_contexts");
    RuntimePortService impl(repo);
    huayan::application::runtime::IEngineService& engine = impl;
    huayan::application::runtime::IRuleService& rules = impl;

    // #1437: the legacy DTO contains identity only, not immutable package bytes.
    // It must fail closed instead of fabricating a loaded RuntimeInstance.
    RuntimeLoadRequest legacy;
    legacy.packageId = "pkg.reactor.v1";
    legacy.profileId = "default";
    legacy.requestedBy = "operator0";
    const auto rejected = engine.loadRuntimePackage(legacy);
    CHECK(!rejected.success, "identity-only load is rejected");
    CHECK(rejected.instanceId.empty(), "identity-only rejection creates no instance id");
    CHECK(rejected.message.find("RUNTIME_PACKAGE_BYTES_REQUIRED") != std::string::npos,
          "identity-only rejection has stable diagnostic");
    CHECK(engine.listRuntimeInstances().empty(), "identity-only rejection creates no repository instance");

    // Seed one repository instance directly to retain coverage of the remaining
    // legacy query/state/action adapter methods. This is NOT RuntimePackage load evidence.
    const auto seeded = repo.loadPackage(legacy);
    const std::string instId = seeded.instanceId;
    CHECK(!instId.empty(), "test fixture repository instance created");

    const auto inst = engine.getRuntimeInstance(instId);
    CHECK(inst.has_value(), "get: instance exists");
    CHECK(inst->packageId == legacy.packageId, "get: package id round-trip");
    CHECK(inst->profileId == "default", "get: profile id round-trip");
    CHECK(engine.listRuntimeInstances().size() == 1, "list: one fixture instance");

    const auto status = engine.getRuntimeStatus(instId);
    CHECK(status.instanceId == instId, "status: instance id");
    CHECK(status.status == "loaded", "status: loaded");
    CHECK(status.currentState == "ready", "status: ready");

    const auto unloadUnknown = engine.unloadRuntimeInstance("no-such-instance", "operator1");
    CHECK(!unloadUnknown.success, "unload unknown: success=false");
    CHECK(unloadUnknown.message == "instance not found", "unload unknown: message");
    const auto unloadInvalid = engine.unloadRuntimeInstance("", "operator1");
    CHECK(!unloadInvalid.success, "unload invalid: success=false");
    CHECK(unloadInvalid.message.find("ENGINE_PARAM_ERROR") != std::string::npos,
          "unload invalid: repo error surfaced");
    CHECK(!engine.getRuntimeInstance("").has_value(), "get invalid: nullopt");

    // Rules.
    const RuntimeRule registered = rules.registerRule(makeRule("rule.temp.high", "temp > 100"));
    CHECK(registered.ruleId == "rule.temp.high", "register rule");
    CHECK(rules.listRules().size() == 1, "list rules");
    const auto fetched = rules.getRule("rule.temp.high");
    CHECK(fetched && fetched->expression == "temp > 100", "get rule");

    RuleEvaluationRequest passReq;
    passReq.ruleId = "rule.temp.high";
    passReq.inputs["temp"] = "120";
    passReq.requestedBy = "operator0";
    const auto passResult = rules.evaluateRule(passReq);
    CHECK(passResult.passed, "evaluate pass");
    CHECK(passResult.output == "alarm.high", "evaluate output");

    RuntimeRule compact = makeRule("rule.temp.compact", "temp>100");
    rules.registerRule(compact);
    RuleEvaluationRequest compactReq;
    compactReq.ruleId = compact.ruleId;
    compactReq.inputs["temp"] = "120";
    CHECK(rules.evaluateRule(compactReq).passed, "compact expression");

    RuleEvaluationRequest failReq = passReq;
    failReq.inputs["temp"] = "90";
    CHECK(!rules.evaluateRule(failReq).passed, "evaluate false branch");
    RuleEvaluationRequest missingReq;
    missingReq.ruleId = "rule.does.not.exist";
    const auto missingResult = rules.evaluateRule(missingReq);
    CHECK(!missingResult.passed && !missingResult.errors.empty(), "missing rule fails explicitly");

    rules.disableRule("rule.temp.high");
    CHECK(rules.getRule("rule.temp.high")->status == "disabled", "disable rule");
    rules.enableRule("rule.temp.high");
    CHECK(rules.getRule("rule.temp.high")->status == "active", "enable rule");
    rules.disableRule("rule.unknown");
    CHECK(rules.listRules().size() == 2, "unknown rule disable is no-op");
    bool threw = false;
    try { (void)rules.registerRule(makeRule("", "temp > 0")); }
    catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw, "empty rule id rejected");

    // Actions.
    huayan::application::runtime::IActionService& actions = impl;
    RuntimeAction act;
    act.actionId = "act.pump.start";
    act.actionName = "start pump";
    act.params["speed"] = "50";
    act.createdBy = "unit-test";
    CHECK(actions.registerAction(act).actionId == act.actionId, "register action");
    ActionRequest actReq;
    actReq.actionId = act.actionId;
    actReq.requestedBy = "operator0";
    actReq.reason = "startup";
    const ActionExecution exec = actions.requestAction(actReq);
    CHECK(!exec.executionId.empty() && exec.status == "succeeded", "execute action");
    CHECK(actions.getActionExecution(exec.executionId).has_value(), "get execution");
    CHECK(actions.listActionExecutions(act.actionId).size() == 1, "list action executions");
    CHECK(actions.confirmAction(exec.executionId, "operator1").success, "confirm success");
    CHECK(!actions.cancelAction(exec.executionId, "operator2").success, "cancel completed execution rejected");
    CHECK(!actions.confirmAction("no-such-exec", "operator3").success, "unknown execution rejected");

    bool threwRegister = false;
    try { (void)actions.registerAction(RuntimeAction{}); }
    catch (const std::invalid_argument&) { threwRegister = true; }
    CHECK(threwRegister, "empty action id rejected");
    bool threwRequest = false;
    try { (void)actions.requestAction(ActionRequest{}); }
    catch (const std::invalid_argument&) { threwRequest = true; }
    CHECK(threwRequest, "empty action request rejected");

    // State + snapshots.
    RuntimeStateValue v1;
    v1.instanceId = instId;
    v1.name = "temp";
    v1.value = "95";
    repo.setStateValue(v1);
    RuntimeStateValue v2 = v1;
    v2.name = "pressure";
    v2.value = "3";
    repo.setStateValue(v2);
    CHECK(repo.getInstanceState(instId).size() == 2, "repository state values");

    huayan::application::runtime::IStateService& state = impl;
    RuntimeStateValue pv;
    pv.instanceId = instId;
    pv.name = "flow";
    pv.value = "42";
    pv.valueId = "ignored-by-repo";
    state.putStateValue(pv);
    const auto byComposite = state.getStateValue(instId + "/flow");
    CHECK(byComposite && byComposite->value == "42", "state composite id");
    CHECK(!state.getStateValue("flow"), "invalid composite state id");
    CHECK(state.listStateValues(instId).size() == 3, "list state values");

    const auto portSnap = state.createSnapshot(instId);
    CHECK(!portSnap.snapshotId.empty(), "snapshot created");
    CHECK(state.getSnapshot(portSnap.snapshotId).has_value(), "snapshot retrievable");
    for (int i = 0; i < 20; ++i) (void)state.createSnapshot(instId);
    CHECK(!state.getSnapshot(portSnap.snapshotId).has_value(), "snapshot FIFO bound");

    StateSubscription subSpec;
    subSpec.instanceId = instId;
    subSpec.valueNames = {"temp", "pressure"};
    const auto sub = state.createSubscription(subSpec);
    CHECK(!sub.subscriptionId.empty() && sub.status == "active", "subscription registered");
    state.removeSubscription(sub.subscriptionId);
    state.removeSubscription("no-such-sub");

    const auto unloaded = engine.unloadRuntimeInstance(instId, "operator2");
    CHECK(unloaded.success, "fixture instance unload succeeds");

    std::cout << "test_RuntimePortService: passed=" << passed << " failed=" << failed << '\n';
    return failed == 0 ? 0 : 1;
}
