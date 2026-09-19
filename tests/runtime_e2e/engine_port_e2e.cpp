/// Huayan V0.5.x — `#2836` 片 `b1` 集成测试：**装载 → 状态 → 规则评估 → 启停 → 卸载**
///
/// 目的：在"真实仓储 + 真实适配器"上跑通完整端口链路（非单方法碎片），验证
/// `application::runtime::IEngineService` / `IRuleService` 的端到端行为与错误语义；
/// 全程经**基类引用**调用（保证测的是端口契约本身）。
///
/// 运行：`ctest -R engine_port_e2e -V`（CMake 已设 `QT_QPA_PLATFORM=offscreen`）。

#include <QDir>
#include <QString>
#include <QtTest/QtTest>

#include <huayan/application/runtime/IRuntimeServices.h>
#include <huayan/domain/runtime/RuntimeModels.h>

#include "RuntimePortService.h"

using huayan::application::runtime::IActionService;
using huayan::application::runtime::IEngineService;
using huayan::application::runtime::IRuleService;
using huayan::domain::runtime::ActionRequest;
using huayan::domain::runtime::RuleEvaluationRequest;
using huayan::domain::runtime::RuntimeAction;
using huayan::domain::runtime::RuntimeLoadRequest;
using huayan::domain::runtime::RuntimeRule;
using huayan::infrastructure::runtime::RuntimePortService;
using huayan::infrastructure::runtime::RuntimeRepository;

class EnginePortE2ETest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<RuntimeRepository> repo;
    std::unique_ptr<RuntimePortService> port;

private Q_SLOTS:
    void initTestCase()
    {
        const QString base = QDir::tempPath() + QStringLiteral("/huayan_engine_port_e2e");
        repo = std::make_unique<RuntimeRepository>((base + QStringLiteral("/instances")).toStdString(),
                                                  (base + QStringLiteral("/contexts")).toStdString());
        port = std::make_unique<RuntimePortService>(*repo);
    }

    /// 完整链路：装载实例 → 查状态 → 注册规则 → 两次评估（真/假）→ 禁用规则 → 卸载实例
    void full_engine_and_rule_flow()
    {
        IEngineService& engine = *port;
        IRuleService& rules = *port;

        // 1) 装载
        RuntimeLoadRequest load;
        load.packageId = QStringLiteral("pkg.line1").toStdString();
        load.profileId = QStringLiteral("prod").toStdString();
        load.requestedBy = QStringLiteral("e2e").toStdString();

        const auto result = engine.loadRuntimePackage(load);
        QVERIFY2(result.success, result.message.c_str());
        const std::string instanceId = result.instanceId;
        QVERIFY(!instanceId.empty());

        // 2) 状态
        const auto status = engine.getRuntimeStatus(instanceId);
        QCOMPARE(QString::fromStdString(status.status), QStringLiteral("loaded"));
        QCOMPARE(QString::fromStdString(status.currentState), QStringLiteral("ready"));
        QCOMPARE(engine.listRuntimeInstances().size(), 1u);

        // 3) 注册规则
        RuntimeRule rule;
        rule.ruleId = QStringLiteral("rule.line1.temp").toStdString();
        rule.ruleName = QStringLiteral("line1 temperature guard").toStdString();
        rule.expression = QStringLiteral("temp > 80").toStdString();
        rule.outputAction = QStringLiteral("alarm.line1.temp").toStdString();
        const auto registered = rules.registerRule(rule);
        QCOMPARE(QString::fromStdString(registered.ruleId), QStringLiteral("rule.line1.temp"));

        // 4) 评估：越限 → 通过并产出动作
        RuleEvaluationRequest breach;
        breach.ruleId = rule.ruleId;
        breach.inputs["temp"] = QStringLiteral("95").toStdString();
        breach.requestedBy = QStringLiteral("e2e").toStdString();
        const auto breachResult = rules.evaluateRule(breach);
        QVERIFY(breachResult.passed);
        QCOMPARE(QString::fromStdString(breachResult.output), QStringLiteral("alarm.line1.temp"));

        // 4b) 评估：正常 → 不通过
        RuleEvaluationRequest normal = breach;
        normal.inputs["temp"] = QStringLiteral("60").toStdString();
        QVERIFY(!rules.evaluateRule(normal).passed);

        // 5) 禁用规则（端口 void ⇒ 以 getRule 验证落地）
        rules.disableRule(rule.ruleId);
        const auto afterDisable = rules.getRule(rule.ruleId);
        QVERIFY(afterDisable.has_value());
        QCOMPARE(QString::fromStdString(afterDisable->status), QStringLiteral("disabled"));

        // 6) 卸载实例
        const auto unloaded = engine.unloadRuntimeInstance(instanceId, QStringLiteral("e2e").toStdString());
        QVERIFY2(unloaded.success, unloaded.message.c_str());
        const auto afterUnload = engine.getRuntimeInstance(instanceId);
        QVERIFY(afterUnload.has_value());
        QCOMPARE(QString::fromStdString(afterUnload->status), QStringLiteral("unloaded"));
    }

    /// 片 b2：动作端口链路 —— 注册 → 请求（同步成功）→ 查询/列举 → 确认（幂等）→ 取消（拒绝）
    void action_port_flow()
    {
        IActionService& actions = *port;

        RuntimeAction act;
        act.actionId = QStringLiteral("act.valve.open").toStdString();
        act.actionName = QStringLiteral("open valve").toStdString();
        act.params["target"] = QStringLiteral("V-01").toStdString();
        act.createdBy = QStringLiteral("e2e").toStdString();
        const auto registered = actions.registerAction(act);
        QCOMPARE(QString::fromStdString(registered.actionId), QStringLiteral("act.valve.open"));

        ActionRequest req;
        req.actionId = act.actionId;
        req.requestedBy = QStringLiteral("e2e").toStdString();
        const auto exec = actions.requestAction(req);
        QVERIFY(!exec.executionId.empty());
        QCOMPARE(QString::fromStdString(exec.status), QStringLiteral("succeeded"));
        QCOMPARE(QString::fromStdString(exec.actionId), QStringLiteral("act.valve.open"));

        QVERIFY(actions.getActionExecution(exec.executionId).has_value());
        QCOMPARE(actions.listActionExecutions(act.actionId).size(), 1u);
        QVERIFY(actions.listActionExecutions("act.absent").empty());

        // 已 succeeded ⇒ 确认幂等成功、取消被拒绝
        QVERIFY(actions.confirmAction(exec.executionId, QStringLiteral("e2e").toStdString()).success);
        QVERIFY(!actions.cancelAction(exec.executionId, QStringLiteral("e2e").toStdString()).success);
        QVERIFY(!actions.confirmAction("no-such-exec", "e2e").success);
    }

    /// 错误语义：非法/未知输入不得外泄异常，而应以失败结果或空值表达
    void error_semantics_are_port_shaped()
    {
        IEngineService& engine = *port;
        IRuleService& rules = *port;

        RuntimeLoadRequest bad;
        const auto badLoad = engine.loadRuntimePackage(bad);  // packageId 为空
        QVERIFY(!badLoad.success);
        QVERIFY(badLoad.message.find("ENGINE_PARAM_ERROR") != std::string::npos);

        QVERIFY(!engine.getRuntimeInstance(std::string_view{}).has_value());
        QVERIFY(!engine.unloadRuntimeInstance("nope", "e2e").success);

        RuleEvaluationRequest missing;
        missing.ruleId = "rule.nowhere";
        const auto missingResult = rules.evaluateRule(missing);
        QVERIFY(!missingResult.passed);
        QVERIFY(!missingResult.errors.empty());
    }
};

QTEST_MAIN(EnginePortE2ETest)
#include "engine_port_e2e.moc"
