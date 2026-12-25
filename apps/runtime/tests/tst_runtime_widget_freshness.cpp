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
#include <QColor>
#include <QEvent>
#include <QMetaObject>
#include <QObject>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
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
    check(w->property("__displayValue").toString() == QString::fromUtf8("0 · 历史")
              && !w->property("__statusVisible").toBool(),
          "metric display: stale retains historical value (marked 历史) but not NORMAL");
    w->setProperty("tagFreshness", QStringLiteral("fresh"));
    check(!w->property("__statusVisible").toBool(),
          "metric display: unknown connection cannot present Fresh Good as normal");
    w->setProperty("tagConnectivity", QStringLiteral("connected"));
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
                  && labeled->property("__qualityLabel").toString() == QString::fromUtf8("从未观测"),
              "labeled value: never-observed suppresses design value and normal status");
        labeled->setProperty("tagFreshness", QStringLiteral("stale"));
        check(labeled->property("__displayValue").toString() == QString::fromUtf8("86.5 · 历史")
                  && !labeled->property("__statusVisible").toBool()
                  && labeled->property("__qualityLabel").toString() == QString::fromUtf8("陈旧·历史"),
              "labeled value: stale keeps historical value (marked) but not normal status");
        labeled->setProperty("tagFreshness", QStringLiteral("fresh"));
        check(!labeled->property("__statusVisible").toBool(),
              "labeled value: unknown connection cannot present Fresh Good as normal");
        labeled->setProperty("tagConnectivity", QStringLiteral("connected"));
        check(labeled->property("__displayValue").toString() == QStringLiteral("86.5")
                  && labeled->property("__statusVisible").toBool(),
              "labeled value: fresh Good restores value and status");
        labeled->setProperty("tagQuality", 1);
        check(!labeled->property("__statusVisible").toBool()
                  && labeled->property("__qualityLabel").toString() == QString::fromUtf8("新鲜·BAD"),
              "labeled value: fresh Bad (explicitly fresh) cannot show normal status");
        // 连接轴独立：离线保留值与重连待新样本不得冒充 Fresh Good。
        labeled->setProperty("tagQuality", 0);
        labeled->setProperty("tagFreshness", QStringLiteral("stale"));
        labeled->setProperty("tagConnectivity", QStringLiteral("connected"));
        check(labeled->property("__qualityLabel").toString() == QString::fromUtf8("重连待新样本")
                  && !labeled->property("__statusVisible").toBool(),
              "labeled value: reconnect+stale shows reconnect-pending, never Fresh Good");
        labeled->setProperty("tagConnectivity", QStringLiteral("disconnected"));
        check(labeled->property("__qualityLabel").toString() == QString::fromUtf8("离线·保留值")
                  && labeled->property("__displayValue").toString().contains(QString::fromUtf8("历史")),
              "labeled value: offline keeps value explicitly marked historical, not live");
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
        check(light->property("__effectiveState").toString() == QStringLiteral("offline"),
              "status light: unknown connection cannot show normal");
        light->setProperty("tagConnectivity", QStringLiteral("connected"));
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
        check(pumpText("pumpFlowValue") == QString::fromUtf8("12.5 m³/h · 连接未知")
                  && !pump->property("__effectiveIsRunning").toBool(),
              "pump: unknown connection retains explicitly marked historical value");
        pump->setProperty("tagConnectivity", QStringLiteral("connected"));
        check(pumpText("pumpFlowValue") == QString::fromUtf8("12.5 m³/h · 陈旧")
                  && pumpText("pumpRpmValue") == QString::fromUtf8("—")
                  && pump->property("__effectiveCurrentState").toInt() == 3
                  && !pump->property("__effectiveIsRunning").toBool(),
              "pump: stale keeps historical bound value with explicit suffix, unbound remains dash");

        pump->setProperty("tagFreshness", QStringLiteral("fresh"));
        check(!pump->property("__effectiveIsRunning").toBool()
            && pump->property("statusText").toString().contains(QStringLiteral("未知")),
            "pump: measurement-only binding never promotes configured running status");
        bound.insert(QStringLiteral("isRunning"), true);
        bound.insert(QStringLiteral("hasAlarm"), true);
        pump->setProperty("boundProperties", bound);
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

// 七态语义必须按 canonical 三轴（observation/freshness/sampleQuality/connectivity）解析，
// 不得用 legacy getTagInfo().quality 数字（其 1=Stale 与 canonical SampleQuality=Uncertain 冲突）。
void checkEquipmentState(QQmlEngine& engine)
{
    for (const QString& kind : {QStringLiteral("Valve"), QStringLiteral("Tank")}) {
        QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/huayan/runtime/components/HyIndustrial%1Runtime.qml").arg(kind)));
        QObject* widget = component.create();
        check(widget != nullptr, "equipment actual registered QRC entry loads");
        if (!widget) continue;
        const QByteArray field = kind == QStringLiteral("Valve") ? "openPercent" : "level";
        const QByteArray valid = kind == QStringLiteral("Valve") ? "hasOpen" : "hasLevel";
        widget->setProperty(field.constData(), 0.0);
        widget->setProperty("hasAlarm", false);
        check(!widget->property(valid.constData()).toBool() && widget->property("statusText").toString().contains(QStringLiteral("无观测")),
              "equipment configured default never becomes real sample");
        widget->setProperty("tagFreshness", QStringLiteral("fresh"));
        widget->setProperty("tagConnectivity", QStringLiteral("connected"));
        widget->setProperty("tagQuality", 0);
        QVariantMap bound{{QString::fromLatin1(field), true}};
        widget->setProperty("boundProperties", bound);
        const QString measurementOnly = widget->property("statusText").toString();
        check(widget->property(valid.constData()).toBool() && measurementOnly.contains(QStringLiteral("0%"))
            && measurementOnly.contains(QStringLiteral("告警未配置")), "legal zero and unconfigured alarm remain distinct");
        bound.insert(QStringLiteral("hasAlarm"), true); widget->setProperty("boundProperties", bound);
        widget->setProperty("hasAlarm", true);
        check(widget->property("statusText").toString().contains(QStringLiteral("报警")), "valid observed alarm has explicit text");
        widget->setProperty("hasAlarm", false);
        const QString textBefore = widget->property("statusText").toString();
        QQmlComponent theme(&engine);
        theme.setData("import QtQuick\nQtObject { property color themeSuccess: '#112233'; property color themeMuted: '#112233'; property color themeDanger: '#112233'; property color themeWarning: '#112233' }", QUrl());
        QObject* palette = theme.create();
        check(palette && widget->setProperty("theme", QVariant::fromValue(palette)), "real alternative palette injected");
        check(widget->property("statusText").toString() == textBefore && widget->property("statusColor").value<QColor>() == QColor(QStringLiteral("#112233")), "theme changes color only, not equipment semantics");
        widget->setProperty("tagFreshness", QStringLiteral("stale"));
        check(!widget->property(valid.constData()).toBool() && widget->property("statusText").toString().contains(QStringLiteral("陈旧")), "stale values cannot be mistaken for live values");
        widget->setProperty("tagFreshness", QStringLiteral("fresh")); widget->setProperty("tagQuality",1);
        check(widget->property("statusText").toString().contains(QStringLiteral("BAD")), "Bad quality has explicit non-color indication");
        widget->setProperty("tagQuality",0); widget->setProperty("tagConnectivity",QStringLiteral("unknown"));
        check(widget->property("statusText").toString().contains(QStringLiteral("连接未知")), "unknown connectivity cannot claim normal");
        widget->setProperty("tagConnectivity",QStringLiteral("disconnected"));
        check(widget->property("statusText").toString().contains(QStringLiteral("离线")), "offline indication explicit");
        widget->setProperty("tagConnectivity",QStringLiteral("connected")); widget->setProperty(field.constData(),QStringLiteral("0"));
        check(!widget->property(valid.constData()).toBool() && widget->property("statusText").toString().contains(QStringLiteral("无效")), "numeric text cannot impersonate zero");
        widget->setProperty("bindingEvaluationFailed",true);
        check(widget->property("statusText").toString().contains(QStringLiteral("失败")), "binding evaluator failure visible");
        delete widget; delete palette;
    }
}

void checkTagMetadataStates(QQmlEngine& engine)
{
    QQmlComponent comp(&engine, QUrl(QStringLiteral(
        "qrc:/apps/runtime/qml/components/HyTagMetadataDisplay.qml")));
    if (!comp.isReady()) {
        check(false, "tag metadata: component ready");
        for (const auto& e : comp.errors())
            std::cout << "     " << e.toString().toStdString() << "\n";
        return;
    }
    QObject* w = comp.create();
    if (!w) {
        check(false, "tag metadata: component instantiated");
        return;
    }
    struct WidgetFreshnessCase {
        const char* observation; const char* freshness; const char* quality; const char* conn;
        const char* expectKey; const char* expectLabel; bool expectValue;
    };
    const WidgetFreshnessCase cases[] = {
        {"never-observed", "never-observed", "unknown", "unknown",    "never-observed", "从未观测", false},
        {"never-observed", "never-observed", "unknown", "disconnected","offline",        "离线 · 从未观测", false},
        {"observed",       "fresh",          "good",    "connected",  "fresh-good",     "新鲜 · 质量正常", true},
        {"observed",       "fresh",          "bad",     "connected",  "fresh-bad",      "新鲜 · 质量坏", true},
        {"observed",       "fresh",          "uncertain","connected", "uncertain",      "质量不确定", true},
        {"observed",       "stale",          "good",    "unknown",    "stale",          "陈旧 · 历史值", true},
        // 重连后尚未取得新样本：stale + connected 必须是独立态，绝不显示 Fresh Good。
        {"observed",       "stale",          "good",    "connected",  "reconnect-pending","重连中 · 等待新样本", true},
    };
    for (const auto& c : cases) {
        // QML JS 函数的 QVariantMap 返回值经 Q_RETURN_ARG 不可靠；用 QQmlExpression
        // 在组件 context 下直接求值并取 QVariantMap（既有 Designer 测试同款做法）。
        QQmlContext* ctx = QQmlEngine::contextForObject(w);
        const QString js = QStringLiteral(
            "resolveState({observation:'%1',freshness:'%2',sampleQuality:'%3',"
            "connectivity:'%4',value:12.5})")
                .arg(QString::fromLatin1(c.observation), QString::fromLatin1(c.freshness),
                     QString::fromLatin1(c.quality), QString::fromLatin1(c.conn));
        QQmlExpression expr(ctx, w, js);
        const QVariant r = expr.evaluate();
        const QVariantMap out = r.toMap();
        const bool ok = !expr.hasError()
            && out.value(QStringLiteral("key")).toString() == QString::fromLatin1(c.expectKey)
            && out.value(QStringLiteral("label")).toString() == QString::fromUtf8(c.expectLabel)
            && out.value(QStringLiteral("hasValue")).toBool() == c.expectValue;
        check(ok, std::string("tag metadata [") + c.observation + "," + c.freshness + ","
                  + c.quality + "," + c.conn + "] -> " + c.expectKey
                  + (ok ? "" : (" (got " + out.value(QStringLiteral("key")).toString().toStdString()
                                + "/" + out.value(QStringLiteral("label")).toString().toStdString() + ")")));
    }
    delete w;
}

// The actual product resource URLs exercise the shared runtime entry, design
// preview, and the real Designer host that loads the live asset. The in-process
// test source below supplies controlled canonical tag states; it is not a
// production fallback and never represents a physical device.
void checkStatusLightSemantics(QQmlEngine& engine)
{
    auto instantiate = [&engine](const char* url) -> QObject* {
        QQmlComponent component(&engine, QUrl(QString::fromLatin1(url)));
        if (!component.isReady()) {
            for (const auto& error : component.errors())
                std::cout << error.toString().toStdString() << "\n";
            check(false, std::string("status light resource ready: ") + url);
            return nullptr;
        }
        QObject* result = component.create();
        check(result != nullptr, std::string("status light component instantiated: ") + url);
        return result;
    };
    auto text = [](QObject* light) {
        auto* label = light->findChild<QObject*>(QStringLiteral("statusLightStateText"));
        return label ? label->property("text").toString() : QString();
    };

    QObject* shared = instantiate("qrc:/apps/runtime/qml/components/common/HyStatusLight.qml");
    QObject* preview = instantiate("qrc:/huayan/designer/components/HyIndustrialStatusLightPreview.qml");
    if (!shared || !preview) {
        delete shared;
        delete preview;
        return;
    }
    shared->setProperty("tagQuality", 0);
    shared->setProperty("tagFreshness", QStringLiteral("fresh"));
    shared->setProperty("tagConnectivity", QStringLiteral("connected"));
    shared->setProperty("showLabel", false);
    preview->setProperty("showLabel", false);
    shared->setProperty("state", QStringLiteral("normal"));
    preview->setProperty("state", QStringLiteral("normal"));
    const QColor sharedGood = shared->property("stateColor").value<QColor>();
    const QColor previewGood = preview->property("dotColor").value<QColor>();
    struct StateCase { const char* raw; const char* expected; bool good; };
    const StateCase cases[] = {
        {"normal", "正常", true}, {"run", "正常", true}, {"运行", "正常", true},
        {"true", "正常", true}, {"1", "正常", true}, {"stop", "停止", false},
        {"false", "停止", false}, {"0", "停止", false}, {"故障", "告警", false},
        {"warning", "预警", false}, {"offline", "离线", false},
        {"disabled", "禁用", false}, {"", "未知状态", false},
        {"garbage", "未知状态", false}, {"42", "未知状态", false}
    };
    for (const auto& c : cases) {
        shared->setProperty("state", QString::fromUtf8(c.raw));
        preview->setProperty("state", QString::fromUtf8(c.raw));
        check(text(shared) == QString::fromUtf8(c.expected)
              && text(preview) == QString::fromUtf8(c.expected)
              && (shared->property("stateColor").value<QColor>() == sharedGood) == c.good
              && (preview->property("dotColor").value<QColor>() == previewGood) == c.good,
              std::string("shared/preview consistent state and non-color label: ") + c.raw);
    }
    shared->setProperty("state", QStringLiteral("normal"));
    shared->setProperty("tagConnectivity", QStringLiteral("disconnected"));
    check(text(shared) == QStringLiteral("离线")
          && shared->property("stateColor").value<QColor>() != sharedGood,
          "shared: disconnect suppresses retained Good value and label");
    preview->setProperty("state", QStringLiteral("normal"));
    preview->setProperty("offlinePreview", true);
    check(text(preview) == QStringLiteral("无观测数据")
          && preview->property("dotColor").value<QColor>() != previewGood,
          "preview: offline overrides configured sample");
    preview->setProperty("offlinePreview", false);
    preview->setProperty("tagConnectivity", QStringLiteral("connected"));
    preview->setProperty("tagFreshness", QStringLiteral("stale"));
    check(text(preview).contains(QStringLiteral("陈旧")) && preview->property("dotColor").value<QColor>() != previewGood,
          "isolated status light explicitly marks stale history, not configured normal");
    preview->setProperty("tagFreshness", QStringLiteral("never-observed"));
    check(text(preview) == QStringLiteral("无观测数据"), "isolated status light no observation overrides retained state");
    preview->setProperty("tagFreshness", QString());
    preview->setProperty("tagConnectivity", QString());
    check(text(preview) == QStringLiteral("正常"), "leaving isolated status light replay restores design semantic");
    delete shared;
    delete preview;

    for (const bool valve : {true, false}) {
        QObject* equipment = instantiate(valve ? "qrc:/huayan/designer/components/HyIndustrialValvePreview.qml"
                                             : "qrc:/huayan/designer/components/HyIndustrialTankPreview.qml");
        if (!equipment) continue;
        const char* value = valve ? "openPercent" : "level";
        const char* valid = valve ? "hasOpen" : "hasLevel";
        equipment->setProperty(value, 0.0);
        equipment->setProperty("hasAlarm", false);
        equipment->setProperty("tagConnectivity", QStringLiteral("connected"));
        equipment->setProperty("tagFreshness", QStringLiteral("fresh"));
        check(equipment->property(valid).toBool(), "isolated equipment accepts valid numeric zero");
        equipment->setProperty("tagFreshness", QStringLiteral("stale"));
        check(equipment->property(valid).toBool() && equipment->property("statusText").toString().contains(QStringLiteral("陈旧")),
              "isolated equipment stale retains history with explicit non-live status");
        equipment->setProperty("tagFreshness", QStringLiteral("never-observed"));
        check(!equipment->property(valid).toBool() && equipment->property("statusText").toString() == QStringLiteral("无观测数据"),
              "isolated equipment no observation suppresses configured numeric fact");
        equipment->setProperty("tagFreshness", QString());
        equipment->setProperty("tagConnectivity", QString());
        check(equipment->property(valid).toBool() && !equipment->property("statusText").toString().contains(QStringLiteral("陈旧")),
              "design equipment restored when isolated scenario is removed");
        delete equipment;
    }

    QQmlComponent controlled(&engine);
    controlled.setData(R"(
        import QtQuick
        QtObject {
            property var samples: ({})
            signal tagValueChanged(string name, var value)
            signal tagQualityChanged(string name, int quality, string qualityString)
            signal tagRuntimeStateChanged(string name)
            signal tagAdded(string name)
            signal tagRemoved(string name)
            function getTagCurrentState(name) { return samples[name] || ({}) }
            function setSample(name, info) {
                const next = Object.assign({}, samples)
                next[name] = info
                samples = next
                tagRuntimeStateChanged(name)
            }
            function removeSample(name) {
                const next = Object.assign({}, samples)
                delete next[name]
                samples = next
                tagRemoved(name)
            }
        }
    )", QUrl(QStringLiteral("qrc:/tests/StatusLightControlledSource.qml")));
    QObject* source = controlled.create();
    check(source != nullptr, "controlled canonical source instantiated");
    if (!source) return;
    engine.rootContext()->setContextProperty(QStringLiteral("tagManager"), source);
    auto evaluate = [source](const QString& code) {
        QQmlExpression expr(QQmlEngine::contextForObject(source), source, code);
        expr.evaluate();
        if (expr.hasError()) std::cout << expr.error().toString().toStdString() << "\n";
        return !expr.hasError();
    };
    const QString good = QStringLiteral("{value:'run',freshness:'fresh',sampleQuality:'good',connectivity:'connected'}");
    check(evaluate(QStringLiteral("setSample('motor_status',%1); setSample('asset_status',%1)").arg(good)),
          "controlled source seeded two distinct tags");

    QObject* host = instantiate("qrc:/apps/designer/qml/components/HyComponentHost.qml");
    if (host) {
        auto metadata = [](const QVariantList& bindings) {
            return QVariantMap{
                {QStringLiteral("type"), QStringLiteral("IndustrialStatusLight")},
                {QStringLiteral("designerEntryUri"), QStringLiteral("qrc:/huayan/designer/components/HyIndustrialStatusLightPreview.qml")},
                {QStringLiteral("bindingModels"), bindings}
            };
        };
        host->setProperty("componentMetadata", metadata({}));
        host->setProperty("componentProperties", QVariantMap{
            {QStringLiteral("state"), QStringLiteral("normal")},
            {QStringLiteral("on"), true},
            {QStringLiteral("status"), QStringLiteral("normal")}
        });
        host->setProperty("livePreview", true);
        QCoreApplication::processEvents();
        QObject* label = host->findChild<QObject*>(QStringLiteral("statusLightStateText"));
        check(label && host->property("ready").toBool(), "actual Designer host loads live state light");
        auto hostText = [&host] {
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
            QCoreApplication::processEvents();
            auto* rendered = host->findChild<QObject*>(QStringLiteral("statusLightStateText"));
            return rendered ? rendered->property("text").toString() : QString();
        };
        check(hostText() == QStringLiteral("无观测数据"),
              "unbound live host ignores configured example and motor_status");
        const QVariantMap binding{
            {QStringLiteral("sourceRef"), QStringLiteral("asset_status")},
            {QStringLiteral("targetProperty"), QStringLiteral("state")}
        };
        host->setProperty("componentMetadata", metadata({binding}));
        check(hostText() == QStringLiteral("正常"), "exact project binding restores fresh Good state");
        auto hostColor = [&host] {
            auto* rendered = host->findChild<QObject*>(QStringLiteral("statusLightStateText"));
            return rendered ? rendered->property("color").value<QColor>() : QColor();
        };
        const QColor liveGood = hostColor();
        check(liveGood.isValid(), "live host rendered an actual good-state color");
        check(evaluate(QStringLiteral("setSample('asset_status',{value:'garbage',freshness:'fresh',sampleQuality:'good',connectivity:'connected'})"))
              && hostText() == QStringLiteral("未知状态") && hostColor() != liveGood,
              "fresh Good with invalid state is unknown and not green");
        check(evaluate(QStringLiteral("setSample('asset_status',{value:'run',freshness:'fresh',sampleQuality:'good',connectivity:'disconnected'})"))
              && hostText() == QStringLiteral("离线") && hostColor() != liveGood,
              "connectivity-only notification removes false normal");
        check(evaluate(QStringLiteral("setSample('asset_status',{value:'run',freshness:'stale',sampleQuality:'good',connectivity:'connected'})"))
              && hostText().contains(QStringLiteral("待新样本")) && hostColor() != liveGood,
              "reconnect stale is not live Good");
        check(evaluate(QStringLiteral("setSample('asset_status',%1)").arg(good))
              && hostText() == QStringLiteral("正常"), "new connected sample restores normal");
        check(evaluate(QStringLiteral("setSample('asset_status',{value:'run',freshness:'fresh',sampleQuality:'bad',connectivity:'connected'})"))
              && hostText() == QStringLiteral("数据质量·BAD"), "bad sample does not remain green");
        check(evaluate(QStringLiteral("removeSample('asset_status')"))
              && hostText() == QStringLiteral("无观测数据"), "removed source clears retained value");
        check(evaluate(QStringLiteral("setSample('asset_status',%1)").arg(good))
              && hostText() == QStringLiteral("正常"), "re-added state source resolves normally");
        host->setProperty("componentMetadata", metadata({}));
        check(hostText() == QStringLiteral("无观测数据"), "cleared binding removes previous sample");
        host->setProperty("componentMetadata", metadata({binding, binding}));
        check(hostText() == QStringLiteral("无观测数据"), "ambiguous multiple state sources fail closed");
        QVariantMap transformed = binding;
        transformed[QStringLiteral("sourcePath")] = QStringLiteral("other");
        host->setProperty("componentMetadata", metadata({transformed}));
        check(hostText() == QStringLiteral("无观测数据"), "unsupported source path fails closed");
        host->setProperty("livePreview", false);
        check(hostText() == QStringLiteral("正常"), "configured preview remains explicitly separate");
        host->setProperty("componentProperties", QVariantMap());
        check(hostText() == QStringLiteral("未知状态"), "removed configured state does not retain old example");
        delete host;
    }
    QObject* pumpHost = instantiate("qrc:/apps/designer/qml/components/HyComponentHost.qml");
    if (pumpHost) {
        const auto bindingFor = [](const QString& sourceName, const QString& field) {
            return QVariantMap{{QStringLiteral("sourceRef"), sourceName},
                               {QStringLiteral("targetProperty"), field}};
        };
        const auto pumpMeta = [](const QVariantList& bindings) {
            return QVariantMap{
                {QStringLiteral("type"), QStringLiteral("IndustrialPump")},
                {QStringLiteral("designerEntryUri"), QStringLiteral("qrc:/huayan/designer/components/HyIndustrialPumpPreview.qml")},
                {QStringLiteral("bindingModels"), bindings}};
        };
        pumpHost->setProperty("componentMetadata", pumpMeta({}));
        pumpHost->setProperty("componentProperties", QVariantMap{
            {QStringLiteral("isRunning"), true}, {QStringLiteral("hasAlarm"), false},
            {QStringLiteral("currentState"), 0}});
        pumpHost->setProperty("livePreview", true);
        auto pumpText = [&pumpHost] {
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
            QCoreApplication::processEvents();
            auto* rendered = pumpHost->findChild<QObject*>(QStringLiteral("pumpLiveStatusText"));
            return rendered ? rendered->property("text").toString() : QString();
        };
        check(pumpHost->property("ready").toBool() && pumpText().contains(QStringLiteral("未知")),
              "actual Designer live pump never reads default configured running state");
        check(evaluate(QStringLiteral("setSample('pump_flow',{value:0,freshness:'fresh',sampleQuality:'good',connectivity:'connected'})")),
              "controlled pump flow zero");
        const QVariantMap flowBinding = bindingFor(QStringLiteral("pump_flow"), QStringLiteral("flowRate"));
        pumpHost->setProperty("componentMetadata", pumpMeta({flowBinding}));
        check(pumpText().contains(QStringLiteral("未知")), "measurement-only Good not inferred as running");
        const QVariantMap runningBinding = bindingFor(QStringLiteral("pump_running"), QStringLiteral("isRunning"));
        const QVariantMap alarmBinding = bindingFor(QStringLiteral("pump_alarm"), QStringLiteral("hasAlarm"));
        pumpHost->setProperty("componentMetadata", pumpMeta({flowBinding, runningBinding, alarmBinding}));
        check(evaluate(QStringLiteral("setSample('pump_running',{value:true,freshness:'fresh',sampleQuality:'good',connectivity:'connected'}); setSample('pump_alarm',{value:false,freshness:'fresh',sampleQuality:'good',connectivity:'connected'})"))
              && pumpText() == QStringLiteral("运行"), "correct fresh Good bindings produce visible running state");
        check(evaluate(QStringLiteral("setSample('pump_running',{value:true,freshness:'stale',sampleQuality:'good',connectivity:'connected'})"))
              && pumpText().contains(QStringLiteral("待新样本")), "reconnect stale pump is not running");
        check(evaluate(QStringLiteral("setSample('pump_running',{value:false,freshness:'fresh',sampleQuality:'good',connectivity:'connected'})"))
              && pumpText() == QStringLiteral("停止"), "fresh false is distinct from unknown");
        check(evaluate(QStringLiteral("removeSample('pump_running')"))
              && !pumpText().isEmpty() && pumpText() != QStringLiteral("停止"), "removed source clears previous running fact");
        pumpHost->setProperty("componentMetadata", pumpMeta({}));
        check(pumpText().contains(QStringLiteral("未知")), "unbound reused live pump clears previous source");
        delete pumpHost;
    }
    engine.rootContext()->setContextProperty(QStringLiteral("tagManager"), static_cast<QObject*>(nullptr));
    delete source;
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
    }
    // HyMetricCard/HyLabeledValue/HyPump 的 __qualityLabel 明确标注时效与质量
    // （"新鲜·Good"/"陈旧·历史"/"从未观测"），比 Gauge/Trend 的短标签更诚实。
    const FreshnessCase honestCases[] = {
        {"never-observed", 0, "从未观测"},
        {"stale",          0, "陈旧·历史"},
        {"fresh",          0, "新鲜·Good"},
        {"fresh",          1, "新鲜·BAD"},
        {"fresh",          2, "Uncertain"},
    };
    for (const auto& c : honestCases) {
        checkWidget(engine,
                    "qrc:/apps/runtime/qml/components/common/HyMetricCard.qml",
                    c.mode, c.quality, c.expect);
    }

    checkMetricDisplay(engine);
    checkIndustrialComponentState(engine);
    checkEquipmentState(engine);
    checkTagMetadataStates(engine);
    checkStatusLightSemantics(engine);

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    std::cout.flush();
    return g_failures == 0 ? 0 : 1;
}
