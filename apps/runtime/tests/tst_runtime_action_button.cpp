// #1177 阶段② / AGENTS.md 硬规则回归：受控动作按钮必须诚实标注"模拟执行/未接入真实设备"，
// 不冒充真实控制。
//
// 直接实例化 HyButton.qml（纯 QML 组件，无 paho / 完整 shell 依赖），断言：
//   - 未接入真实动作执行器（actionExecutor 为 null / 未配置 area+tag）→ __actionLive=false、
//     actionStateLabel="模拟执行"；
//   - 已接入（actionExecutor 非 null 且 area+tag 已配置）→ __actionLive=true、
//     actionStateLabel="实时控制"。
//
// 用 QGuiApplication（非 QCoreApplication）：HyButton 是 QQuickItem 派生树，实例化需 GUI 应用
// （场景图初始化）；QCoreApplication 会因场景图崩溃。offscreen 平台无需显示器。
//
// 只读断言，不改产品行为。

#include <QGuiApplication>
#include <QObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QUrl>
#include <QString>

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

void checkButton(QQmlEngine& engine, bool live)
{
    QQmlComponent comp(&engine, QUrl(QStringLiteral("qrc:/apps/runtime/qml/dashboard/HyButton.qml")));
    if (!comp.isReady()) {
        check(false, "component ready: HyButton.qml");
        for (const auto& e : comp.errors())
            std::cout << "     " << e.toString().toStdString() << "\n";
        return;
    }
    QObject* w = comp.create();
    if (!w) {
        check(false, "instantiated: HyButton.qml");
        return;
    }

    if (live) {
        // 已接入：给一个非 null 的 actionExecutor + area + tag。
        QObject dummy;
        w->setProperty("actionExecutor", QVariant::fromValue(&dummy));
        w->setProperty("actionArea", QStringLiteral("area1"));
        w->setProperty("actionTag", QStringLiteral("tag1"));
    } else {
        w->setProperty("actionExecutor", QVariant());  // null
        w->setProperty("actionArea", QStringLiteral(""));
        w->setProperty("actionTag", QStringLiteral(""));
    }

    const bool isLive = w->property("__actionLive").toBool();
    const QString label = w->property("actionStateLabel").toString();
    const bool okLive = (isLive == live);
    const bool okLabel = label.compare(live ? QStringLiteral("实时控制") : QStringLiteral("模拟执行")) == 0;
    check(okLive, std::string("HyButton live=") + (live ? "true" : "false")
                  + " -> __actionLive=" + (isLive ? "true" : "false"));
    check(okLabel, std::string("HyButton live=") + (live ? "true" : "false")
                  + " -> label '" + label.toStdString() + "'");
    delete w;
}

}  // namespace

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    std::cout << "== #1177 control-action honest labeling (HyButton) ==\n";
    std::cout.flush();

    QQmlEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));

    checkButton(engine, false);  // 模拟执行（未接入）
    checkButton(engine, true);   // 实时控制（已接入）

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    std::cout.flush();
    return g_failures == 0 ? 0 : 1;
}
