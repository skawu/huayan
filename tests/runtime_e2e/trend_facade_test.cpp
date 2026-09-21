// Huayan V0.5.x — 趋势端口外观（`TrendServiceFacade`）**转发单测**（`#2836` 片 b5；裁定 D87-b / D89 / D90-c）
//
// 目的：补齐 PR #2864 明确登记的缺口 —— 该载体只做了"装配可编译 + 双作用域回归"（集成级），
//       缺**逐方法转发断言**。本测试用**测试替身（FakePort）**逐方法证明外观确实经
//       `application::runtime::ITrendService` 端口转发，且参数形状、返回值、缺省值语义正确。
//
// 口径（逐方法标注，按 D89「真实但不夸大」）：
// | 外观方法 | 断言口径 |
// |---|---|
// | `registerTrendPoint(name, instanceId, unit)` | **经端口** ✓ 三字段 1:1 传入；返回端口 `pointId` |
// | `appendTrendSample(pointId, value, timestamp=0)` | **经端口** ✓ 缺省 `timestamp=0` **原样**传入（补秒由仓储负责） |
// | `queryRecentSamples(pointId, limit)` | **经端口** ✓ `limit` 原样传入（含 `<= 0`）；端口顺序保持；元素为 `{timestamp, value}` |
// | `createTrendSubscription(pointId, callbackInfo="")` | **经端口** ✓ 两字段 1:1；返回端口 `subscriptionId` |
// | `removeTrendSubscription(id)` | **经端口** ✓ id 原样传入 |
// | `setProjectDir(dir)` | **走既有**（端口未覆盖）⇒ 本测试用 `legacy = nullptr` 证明**无崩溃且不触达端口** |
//
// 注意：本测试**不**验证仓储行为（属 `test_MonitorTrendService` / `huayan_trend_binding_port_e2e` 职责），
//       只验证「外观 → 端口」这一层的**转发正确性**。

#include "trend/TrendServiceFacade.h"

#include <huayan/application/runtime/IRuntimeServices.h>

#include <QTest>
#include <QVariantList>
#include <QVariantMap>

#include <string>
#include <vector>

using huayan::application::runtime::ITrendService;
using huayan::domain::runtime::TrendPoint;
using huayan::domain::runtime::TrendSample;
using huayan::domain::runtime::TrendSubscription;
using huayan::runtime::trend::TrendServiceFacade;

namespace {

/// 测试替身：记录每次调用与实参，返回可控结果（不触碰任何仓储/文件）。
class FakeTrendPort final : public ITrendService
{
public:
    TrendPoint registerTrendPoint(const TrendPoint& point) override
    {
        ++registerCount;
        lastRegister = point;
        TrendPoint out = point;
        out.pointId = nextPointId;
        return out;
    }

    void appendTrendSample(const TrendSample& sample) override
    {
        ++appendCount;
        lastSample = sample;
    }

    std::vector<TrendSample> queryRecentSamples(std::string_view pointId, int limit) const override
    {
        ++queryCount;
        lastQueryPointId = std::string(pointId);
        lastQueryLimit = limit;
        if (limit <= 0) return {};
        std::vector<TrendSample> out;
        for (int i = 0; i < limit && i < static_cast<int>(canned.size()); ++i) out.push_back(canned[static_cast<std::size_t>(i)]);
        return out;
    }

    TrendSubscription createTrendSubscription(const TrendSubscription& sub) override
    {
        ++subscribeCount;
        lastSubscription = sub;
        TrendSubscription out = sub;
        out.subscriptionId = nextSubscriptionId;
        return out;
    }

    void removeTrendSubscription(std::string_view subscriptionId) override
    {
        ++unsubscribeCount;
        lastRemovedId = std::string(subscriptionId);
    }

    // ── 观测面 ──
    mutable int registerCount = 0;
    mutable int appendCount = 0;
    mutable int queryCount = 0;
    mutable int subscribeCount = 0;
    mutable int unsubscribeCount = 0;

    std::string nextPointId = "pt-1";
    std::string nextSubscriptionId = "tsub-1";
    std::vector<TrendSample> canned;
    mutable std::string lastQueryPointId;
    mutable int lastQueryLimit = 0;
    std::string lastRemovedId;

    TrendPoint lastRegister{};
    TrendSample lastSample{};
    TrendSubscription lastSubscription{};
};

}  // namespace

class TrendFacadeTest : public QObject
{
    Q_OBJECT

private slots:
    /// 注册：三字段 1:1 经端口；返回值取自端口 `pointId`；空 `pointId` ⇒ 空串（不臆造失败信号）。
    void register_point_forwards_fields_and_returns_port_id()
    {
        FakeTrendPort port;
        TrendServiceFacade facade(port);

        const QString id = facade.registerTrendPoint(QStringLiteral("水温"), QStringLiteral("inst-1"),
                                                     QStringLiteral("degC"));
        QCOMPARE(port.registerCount, 1);
        QCOMPARE(id, QStringLiteral("pt-1"));
        QCOMPARE(QString::fromStdString(port.lastRegister.name), QStringLiteral("水温"));
        QCOMPARE(QString::fromStdString(port.lastRegister.instanceId), QStringLiteral("inst-1"));
        QCOMPARE(QString::fromStdString(port.lastRegister.unit), QStringLiteral("degC"));

        port.nextPointId.clear();
        QCOMPARE(facade.registerTrendPoint(QStringLiteral("x"), QStringLiteral("i"), QStringLiteral("u")),
                 QString());
        QCOMPARE(port.registerCount, 2);
    }

    /// 采样：值与显式时间戳 1:1 传入；**缺省 `timestamp == 0` 原样透传**（补秒属仓储语义，外观不得代填）。
    void append_sample_forwards_value_and_zero_timestamp()
    {
        FakeTrendPort port;
        TrendServiceFacade facade(port);

        facade.appendTrendSample(QStringLiteral("pt-1"), 42.5, 1700000000);
        QCOMPARE(port.appendCount, 1);
        QCOMPARE(QString::fromStdString(port.lastSample.pointId), QStringLiteral("pt-1"));
        QCOMPARE(port.lastSample.value, 42.5);
        QCOMPARE(static_cast<long long>(port.lastSample.timestamp), 1700000000LL);

        facade.appendTrendSample(QStringLiteral("pt-1"), 7.0);  // 缺省 timestamp
        QCOMPARE(port.appendCount, 2);
        QCOMPARE(static_cast<long long>(port.lastSample.timestamp), 0LL);
    }

    /// 查询：`limit` 原样传入（含 `<= 0`）；元素形状 `{timestamp, value}`；端口顺序保持。
    void query_recent_forwards_limit_and_shapes_variant_list()
    {
        FakeTrendPort port;
        port.canned = {TrendSample{"pt-1", 1.5, 100}, TrendSample{"pt-1", 2.5, 200}};
        TrendServiceFacade facade(port);

        const QVariantList out = facade.queryRecentSamples(QStringLiteral("pt-1"), 2);
        QCOMPARE(port.queryCount, 1);
        QCOMPARE(QString::fromStdString(port.lastQueryPointId), QStringLiteral("pt-1"));
        QCOMPARE(port.lastQueryLimit, 2);
        QCOMPARE(out.size(), 2);
        const QVariantMap first = out.at(0).toMap();
        QCOMPARE(first.value(QStringLiteral("timestamp")).toLongLong(), 100LL);
        QCOMPARE(first.value(QStringLiteral("value")).toDouble(), 1.5);
        QCOMPARE(out.at(1).toMap().value(QStringLiteral("value")).toDouble(), 2.5);

        // `limit <= 0` ⇒ 端口约定返回空；外观不得改写语义
        QVERIFY(facade.queryRecentSamples(QStringLiteral("pt-1"), 0).isEmpty());
        QCOMPARE(port.lastQueryLimit, 0);
        QVERIFY(facade.queryRecentSamples(QStringLiteral("pt-1"), -3).isEmpty());
        QCOMPARE(port.lastQueryLimit, -3);
        QCOMPARE(port.queryCount, 3);
    }

    /// 订阅：`pointId` + `callbackInfo` 1:1 经端口；返回端口 `subscriptionId`（只登记，不投递）。
    void subscription_forwards_spec_and_returns_port_id()
    {
        FakeTrendPort port;
        TrendServiceFacade facade(port);

        const QString id = facade.createTrendSubscription(QStringLiteral("pt-1"), QStringLiteral("ui/panel"));
        QCOMPARE(port.subscribeCount, 1);
        QCOMPARE(id, QStringLiteral("tsub-1"));
        QCOMPARE(QString::fromStdString(port.lastSubscription.pointId), QStringLiteral("pt-1"));
        QCOMPARE(QString::fromStdString(port.lastSubscription.callbackInfo), QStringLiteral("ui/panel"));

        facade.createTrendSubscription(QStringLiteral("pt-1"));  // 缺省 callbackInfo
        QCOMPARE(port.subscribeCount, 2);
        QVERIFY(port.lastSubscription.callbackInfo.empty());

        facade.removeTrendSubscription(QStringLiteral("tsub-1"));
        QCOMPARE(port.unsubscribeCount, 1);
        QCOMPARE(QString::fromStdString(port.lastRemovedId), QStringLiteral("tsub-1"));
    }

    /// `setProjectDir`：端口未覆盖 ⇒ 转发既有 `HistoryService`；无 legacy 时必须**静默 no-op 且不触达端口**。
    void set_project_dir_without_legacy_is_safe_noop()
    {
        FakeTrendPort port;
        TrendServiceFacade facade(port, nullptr);

        facade.setProjectDir(QStringLiteral("F:/tmp/huayan-project"));
        QCOMPARE(port.registerCount + port.appendCount + port.queryCount + port.subscribeCount
                     + port.unsubscribeCount,
                 0);
    }
};

QTEST_MAIN(TrendFacadeTest)
#include "trend_facade_test.moc"
