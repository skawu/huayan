// #1177 阶段② / AGENTS.md 硬规则回归：每控件必须诚实呈现 新鲜度/无数据，
// 空值/陈旧不得被误读为实时 Good。
//
// 直接实例化 HyGauge.qml / HyTrend.qml（纯 QML 组件，无 paho / 完整 shell 依赖），
// 断言其只读属性 __qualityLabel 随 tagFreshness / tagQuality 正确切换：
//   never-observed -> "无数据"；stale -> "陈旧"；fresh+0 -> "Good"；
//   fresh+1 -> "BAD"；fresh+2 -> "Uncertain"。
//
// 用 QGuiApplication（非 QCoreApplication）：组件是 QQuickItem 派生树，实例化需 GUI 应用
// （场景图初始化）；QCoreApplication 会因场景图崩溃。offscreen 平台无需显示器。
//
// 只读断言，不改产品行为。

#include <QGuiApplication>
#include <QObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QUrl>
#include <QString>
#include <QVariantMap>

#include <cstdio>
#include <iostream>
#include <string>

namespace {

int g_failures = 0;

void check(bool cond, const std::string& what)
{
    std::cout << "  [" << (cond ? "PASS" : "FAIL") << "] " << what << "\n";
    std::cout.flush();
    if (!cond) ++g_failures;
}

// 实例化组件并断言 __qualityLabel。mode 取值：never-observed / stale / fresh。
void checkWidget(QQmlEngine& engine, const char* url,
                 const char* mode, int quality, const char* expect)
{
    QQmlComponent comp(&engine, QUrl(QString::fromLatin1(url)));
    if (!comp.isReady()) {
        check(false, std::string("component ready: ") + url);
        for (const auto& e : comp.errors())
            std::cout << "     " << e.toString().toStdString() << "\n";
        return;
    }
    QObject* w = comp.create();
    if (!w) {
        check(false, std::string("instantiated: ") + url);
        return;
    }
    w->setProperty("tagFreshness", QString::fromLatin1(mode));
    w->setProperty("tagQuality", quality);
    const QString label = w->property("__qualityLabel").toString();
    // expect 含中文（无数据/陈旧），源文件为 UTF-8，须用 fromUtf8（不可 fromLatin1）。
    const bool ok = label.compare(QString::fromUtf8(expect), Qt::CaseInsensitive) == 0;
    check(ok, std::string(url) + " [" + mode + ",q=" + std::to_string(quality)
              + "] -> label '" + expect + "'" + (ok ? "" : (" (got '" + label.toStdString() + "')")));
    delete w;
}

// #3102: verify the numeric display and NORMAL status, not only the quality badge.
void checkMetricDisplay(QQmlEngine& engine)
{
    QQmlComponent comp(&engine, QUrl(QStringLiteral(
        "qrc:/apps/runtime/qml/components/common/HyMetricCard.qml")));
    if (!comp.isReady()) {
        check(false, "metric display: component ready");
        return;
    }
    QObject* w = comp.create();
    if (!w) {
        check(false, "metric display: component instantiated");
        return;
    }
    w->setProperty("value", QStringLiteral("0"));
    w->setProperty("status", QStringLiteral("normal"));
    w->setProperty("tagQuality", 0);
    w->setProperty("tagFreshness", QStringLiteral("never-observed"));
    check(w->property("__displayValue").toString() == QStringLiteral("—"),
          "metric display: never-observed value is a dash, not measured zero");
    check(!w->property("__statusVisible").toBool(),
          "metric display: never-observed suppresses NORMAL");
    w->setProperty("tagFreshness", QStringLiteral("stale"));
    check(w->property("__displayValue").toString() == QStringLiteral("0")
              && !w->property("__statusVisible").toBool(),
          "metric display: stale retains historical value but not NORMAL");
    w->setProperty("tagFreshness", QStringLiteral("fresh"));
    check(w->property("__displayValue").toString() == QStringLiteral("0")
              && w->property("__statusVisible").toBool(),
          "metric display: fresh Good zero may show NORMAL");
    w->setProperty("tagQuality", 1);
    check(!w->property("__statusVisible").toBool(),
          "metric display: fresh Bad may not show NORMAL");
    delete w;
}

// #3102: industrial components must not promote design defaults or stale/bad
// samples into a live Good/running claim.
void checkIndustrialComponentState(QQmlEngine& engine)
{
    auto instantiate = [&engine](const char* url) -> QObject* {
        QQmlComponent comp(&engine, QUrl(QString::fromLatin1(url)));
        if (!comp.isReady()) {
            check(false, std::string("industrial component ready: ") + url);
            for (const auto& e : comp.errors())
                std::cout << "     " << e.toString().toStdString() << "\n";
            return nullptr;
        }
        QObject* w = comp.create();
        check(w != nullptr, std::string("industrial component instantiated: ") + url);
        return w;
    };

    if (QObject* labeled = instantiate(
            "qrc:/apps/runtime/qml/components/common/HyLabeledValue.qml")) {
        labeled->setProperty("value", QStringLiteral("86.5"));
        labeled->setProperty("status", QStringLiteral("normal"));
        labeled->setProperty("tagQuality", 0);
        labeled->setProperty("tagFreshness", QStringLiteral("never-observed"));
        check(labeled->property("__displayValue").toString() == QStringLiteral("—")
                  && !labeled->property("__statusVisible").toBool()
                  && labeled->property("__qualityLabel").toString() == QString::fromUtf8("无数据"),
              "labeled value: never-observed suppresses design value and normal status");
        labeled->setProperty("tagFreshness", QStringLiteral("stale"));
        check(labeled->property("__displayValue").toString() == QStringLiteral("86.5")
                  && !labeled->property("__statusVisible").toBool()
                  && labeled->property("__qualityLabel").toString() == QString::fromUtf8("陈旧"),
              "labeled value: stale keeps historical value but not normal status");
        labeled->setProperty("tagFreshness", QStringLiteral("fresh"));
        check(labeled->property("__displayValue").toString() == QStringLiteral("86.5")
                  && labeled->property("__statusVisible").toBool(),
              "labeled value: fresh Good restores value and status");
        labeled->setProperty("tagQuality", 1);
        check(!labeled->property("__statusVisible").toBool()
                  && labeled->property("__qualityLabel").toString() == QStringLiteral("BAD"),
              "labeled value: fresh Bad cannot show normal status");
        delete labeled;
    }

    if (QObject* light = instantiate(
            "qrc:/apps/runtime/qml/components/common/HyStatusLight.qml")) {
        light->setProperty("state", QStringLiteral("normal"));
        light->setProperty("tagQuality", 0);
        light->setProperty("tagFreshness", QStringLiteral("never-observed"));
        check(light->property("__effectiveState").toString() == QStringLiteral("offline"),
              "status light: never-observed is offline, not normal");
        light->setProperty("tagFreshness", QStringLiteral("stale"));
        check(light->property("__effectiveState").toString() == QStringLiteral("warning"),
              "status light: stale is warning");
        light->setProperty("tagFreshness", QStringLiteral("fresh"));
        check(light->property("__effectiveState").toString() == QStringLiteral("normal"),
              "status light: fresh Good restores actual state");
        light->setProperty("tagQuality", 1);
        check(light->property("__effectiveState").toString() == QStringLiteral("alarm"),
              "status light: fresh Bad cannot remain normal");
        delete light;
    }

    if (QObject* pump = instantiate(
            "qrc:/apps/common/qml/components/equipment/HyPump.qml")) {
        pump->setProperty("currentState", 0);
        pump->setProperty("isRunning", true);
        pump->setProperty("hasAlarm", false);
        pump->setProperty("flowRate", 12.5);
        pump->setProperty("dischargePressure", 0.42);
        pump->setProperty("rpm", 1480);
        pump->setProperty("valveOpening", 0.65);
        pump->setProperty("tagQuality", 0);
        pump->setProperty("tagFreshness", QStringLiteral("never-observed"));

        auto pumpText = [pump](const char* name) -> QString {
            QObject* label = pump->findChild<QObject*>(QString::fromLatin1(name));
            return label ? label->property("text").toString() : QStringLiteral("<missing>");
        };

        // Design preview: no real binding map, configured values remain visible.
        check(pumpText("pumpFlowValue") == QString::fromUtf8("12.5 m³/h")
                  && pumpText("pumpPressureValue") == QStringLiteral("0.4 MPa")
                  && pumpText("pumpRpmValue") == QStringLiteral("1480 RPM")
                  && pumpText("pumpValveValue") == QStringLiteral("65%"),
              "pump: design preview keeps configured values without pretending measurement");

        // Real Runtime with no bindings must not be treated as Designer preview.
        pump->setProperty("boundProperties", QVariantMap());
        check(pumpText("pumpFlowValue") == QString::fromUtf8("—")
                  && pumpText("pumpPressureValue") == QString::fromUtf8("—")
                  && pumpText("pumpRpmValue") == QString::fromUtf8("—")
                  && pumpText("pumpValveValue") == QString::fromUtf8("—"),
              "pump: zero-binding Runtime context suppresses all configured defaults");

        // Runtime: only flowRate/dischargePressure are bound in the reference pump.
        QVariantMap bound;
        bound.insert(QStringLiteral("flowRate"), true);
        bound.insert(QStringLiteral("dischargePressure"), true);
        pump->setProperty("boundProperties", bound);
        check(pumpText("pumpFlowValue") == QString::fromUtf8("—")
                  && pumpText("pumpPressureValue") == QString::fromUtf8("—")
                  && pumpText("pumpRpmValue") == QString::fromUtf8("—")
                  && pumpText("pumpValveValue") == QString::fromUtf8("—"),
              "pump: never-observed bound values are dashes, not design defaults");
        check(pump->property("__effectiveCurrentState").toInt() == 1
                  && !pump->property("__effectiveIsRunning").toBool(),
              "pump: never-observed is offline and not running");

        pump->setProperty("tagFreshness", QStringLiteral("stale"));
        check(pumpText("pumpFlowValue") == QString::fromUtf8("12.5 m³/h · 陈旧")
                  && pumpText("pumpRpmValue") == QString::fromUtf8("—")
                  && pump->property("__effectiveCurrentState").toInt() == 3
                  && !pump->property("__effectiveIsRunning").toBool(),
              "pump: stale keeps historical bound value with explicit suffix, unbound remains dash");

        pump->setProperty("tagFreshness", QStringLiteral("fresh"));
        check(pumpText("pumpFlowValue") == QString::fromUtf8("12.5 m³/h")
                  && pumpText("pumpPressureValue") == QStringLiteral("0.4 MPa")
                  && pumpText("pumpRpmValue") == QString::fromUtf8("—")
                  && pumpText("pumpValveValue") == QString::fromUtf8("—")
                  && pump->property("__effectiveCurrentState").toInt() == 0
                  && pump->property("__effectiveIsRunning").toBool(),
              "pump: fresh Good restores bound values and running, never invents RPM/valve");

        pump->setProperty("tagQuality", 1);
        check(pumpText("pumpFlowValue") == QString::fromUtf8("12.5 m³/h BAD")
                  && pump->property("__effectiveCurrentState").toInt() == 2
                  && !pump->property("__effectiveIsRunning").toBool(),
              "pump: fresh Bad marks bound values and cannot remain running/normal");
        delete pump;
    }
}

}  // namespace

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    std::cout << "== #1177 per-widget freshness/no-data honest display ==\n";
    std::cout.flush();

    QQmlEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));

    struct FreshnessCase { const char* mode; int quality; const char* expect; };
    const FreshnessCase cases[] = {
        {"never-observed", 0, "无数据"},
        {"stale",          0, "陈旧"},
        {"fresh",          0, "Good"},
        {"fresh",          1, "BAD"},
        {"fresh",          2, "Uncertain"},
    };

    for (const auto& c : cases) {
        checkWidget(engine,
                    "qrc:/apps/runtime/qml/dashboard/HyGauge.qml",
                    c.mode, c.quality, c.expect);
        checkWidget(engine,
                    "qrc:/apps/runtime/qml/dashboard/HyTrend.qml",
                    c.mode, c.quality, c.expect);
        // 指标卡同为运行时控件，须同样诚实呈现样本质量（#1177 数据质量功能落点）。
        checkWidget(engine,
                    "qrc:/apps/runtime/qml/components/common/HyMetricCard.qml",
                    c.mode, c.quality, c.expect);
    }

    checkMetricDisplay(engine);
    checkIndustrialComponentState(engine);

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    std::cout.flush();
    return g_failures == 0 ? 0 : 1;
}
