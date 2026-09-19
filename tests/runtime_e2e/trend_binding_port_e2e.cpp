/// `#2836` 片 b4 —— 集成级端到端：**趋势端口**（`ITrendService`）与**绑定端口**（`IBindingService`）
///
/// 与单测的分工：单测锁**口径细节**（条数语义、错误语义、no-op 等）；本用例验证
/// **端口在真实仓储上跑通完整链路**（注册 → 采样/评估 → 查询 → 订阅/删除），并确认
/// "同一仓储可同时供多个端口使用"（`MonitorRepository` 的 Alarm+Trend 双端口）。
///
/// 说明：本文件直接编译所需仓储与适配器源（不新增库目标），复用既有集成测试范式。

#include <huayan/application/runtime/IRuntimeServices.h>

#include "BindingPortService.h"
#include "BindingRepository.h"
#include "MonitorRepository.h"
#include "MonitorTrendService.h"

#include <QDir>
#include <QObject>
#include <QString>
#include <QTest>

using huayan::application::runtime::IBindingService;
using huayan::application::runtime::ITrendService;
using huayan::domain::runtime::BindingInput;
using huayan::domain::runtime::RuntimeBinding;
using huayan::domain::runtime::TrendPoint;
using huayan::domain::runtime::TrendSample;
using huayan::domain::runtime::TrendSubscription;
using huayan::infrastructure::runtime::BindingPortService;
using huayan::infrastructure::runtime::BindingRepository;
using huayan::infrastructure::runtime::MonitorRepository;
using huayan::infrastructure::runtime::MonitorTrendService;

class TrendBindingPortE2ETest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /// 趋势链路：注册点 → 采样 → 最近 N 条 → 订阅登记/注销
    void trend_port_flow()
    {
        const QString base = QDir::tempPath() + QStringLiteral("/huayan_trend_port_e2e");
        MonitorRepository repo(base.toStdString());
        MonitorTrendService service(repo);
        ITrendService& port = service;

        TrendPoint spec;
        spec.name = QStringLiteral("温度").toStdString();
        spec.instanceId = QStringLiteral("inst-trend-e2e").toStdString();
        spec.unit = QStringLiteral("degC").toStdString();
        const auto point = port.registerTrendPoint(spec);
        QVERIFY(!point.pointId.empty());
        QVERIFY(point.createdAt > 0);

        for (int i = 1; i <= 4; ++i) {
            TrendSample sample;
            sample.pointId = point.pointId;
            sample.value = static_cast<double>(i) * 1.5;
            sample.timestamp = 2000 + i;
            port.appendTrendSample(sample);
        }

        const auto recent = port.queryRecentSamples(point.pointId, 2);
        QCOMPARE(recent.size(), 2u);
        QCOMPARE(recent.back().value, 6.0);
        QVERIFY(port.queryRecentSamples(point.pointId, 0).empty());

        TrendSubscription subSpec;
        subSpec.pointId = point.pointId;
        subSpec.callbackInfo = QStringLiteral("qml://trend/consumer").toStdString();
        const auto sub = port.createTrendSubscription(subSpec);
        QVERIFY(!sub.subscriptionId.empty());
        QCOMPARE(QString::fromStdString(sub.status), QStringLiteral("active"));
        QCOMPARE(repo.listTrendSubscriptions(point.pointId).size(), 1u);
        port.removeTrendSubscription(sub.subscriptionId);
        QVERIFY(!repo.getTrendSubscription(sub.subscriptionId).has_value());
    }

    /// 绑定链路：注册 → 求值（命中/未命中）→ 列举 → 删除
    void binding_port_flow()
    {
        const QString base = QDir::tempPath() + QStringLiteral("/huayan_binding_port_e2e");
        BindingRepository repo(base.toStdString());
        BindingPortService service(repo);
        IBindingService& port = service;

        RuntimeBinding spec;
        spec.instanceId = QStringLiteral("inst-bind-e2e").toStdString();
        spec.inputExpression = QStringLiteral("temperature").toStdString();
        spec.outputProperty = QStringLiteral("text").toStdString();
        spec.outputType = QStringLiteral("text").toStdString();
        const auto binding = port.registerBinding(spec);
        QVERIFY(!binding.bindingId.empty());
        QCOMPARE(port.listBindings(QStringLiteral("inst-bind-e2e").toStdString()).size(), 1u);

        BindingInput hit;
        hit.bindingId = binding.bindingId;
        hit.stateValues[QStringLiteral("temperature").toStdString()] = QStringLiteral("28.5").toStdString();
        const auto evaluated = port.evaluateBinding(hit);
        QVERIFY(evaluated.success);
        QCOMPARE(QString::fromStdString(evaluated.outputValue), QStringLiteral("28.5"));

        BindingInput miss;
        miss.bindingId = binding.bindingId;
        miss.stateValues[QStringLiteral("pressure").toStdString()] = QStringLiteral("1").toStdString();
        const auto failedEval = port.evaluateBinding(miss);
        QVERIFY(!failedEval.success);
        QVERIFY(!failedEval.errors.empty());

        port.removeBinding(binding.bindingId);
        QVERIFY(!port.getBinding(binding.bindingId).has_value());
        port.removeBinding(QStringLiteral("no-such-binding").toStdString());  // 静默 no-op
    }
};

QTEST_MAIN(TrendBindingPortE2ETest)
#include "trend_binding_port_e2e.moc"
