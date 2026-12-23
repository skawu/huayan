// #1177 阶段② / AGENTS.md 硬规则回归：HyRuntimeStatusBar 必须把数据来源
// （设计态/模拟/在线只读）与连接态**分开显示**，且模拟数据须**醒目标记**，
// 绝不冒充真实运行。
//
// 直接实例化 HyRuntimeStatusBar.qml 组件，断言 dataSourceBadge 文本随
// dataSourceMode 正确切换为 "SIMULATED" / "ONLINE-READONLY" / "DESIGN"。
// 纯 QML 组件、不依赖 paho / 完整 shell，可确定性运行（对照
// tst_qml_shell_construction 对完整 shell 实例化的诚实边界）。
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

}  // namespace

int main(int argc, char** argv)
{
    // QGuiApplication（非 QCoreApplication）：HyRuntimeStatusBar 是 QQuickItem 派生树，
    // QQmlComponent::create() 实例化这些项需要 GUI 应用（场景图/渲染循环）。
    QGuiApplication app(argc, argv);
    std::cout << "== #1177 HyRuntimeStatusBar data-source honest marking ==\n";
    std::cout.flush();

    QQmlEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));

    QQmlComponent comp(&engine, QUrl(QStringLiteral(
        "qrc:/apps/runtime/qml/components/HyRuntimeStatusBar.qml")));
    if (!comp.isReady()) {
        std::cout << "  [INFO] component not ready: "
                  << comp.errors().size() << " error(s)\n";
        for (const auto& e : comp.errors())
            std::cout << "     " << e.toString().toStdString() << "\n";
        std::cout.flush();
        std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
                  << g_failures << " failure(s)\n";
        return g_failures == 0 ? 0 : 1;
    }

    QObject* bar = comp.create();
    if (!bar) {
        std::cout << "  [FAIL] HyRuntimeStatusBar could not be instantiated\n";
        std::cout.flush();
        return 1;
    }

    struct RuntimeStatusbarModeCase { const char* mode; const char* expect; };
    const RuntimeStatusbarModeCase cases[] = {
        {"simulated", "SIMULATED"},
        {"online-readonly", "ONLINE-READONLY"},
        {"design", "DESIGN"},
    };
    for (const auto& c : cases) {
        bar->setProperty("dataSourceMode", QString::fromLatin1(c.mode));
        QObject* badge = bar->findChild<QObject*>(QStringLiteral("dataSourceBadge"));
        const bool found = badge != nullptr;
        const QString txt = found ? badge->property("text").toString() : QString();
        const bool ok = found
            && txt.contains(QString::fromLatin1(c.expect), Qt::CaseInsensitive);
        check(ok, std::string("dataSourceMode='") + c.mode + "' -> badge contains '"
                  + c.expect + "'" + (found ? "" : " (badge missing)"));
        if (!ok && found)
            std::cout << "     badge text='" << txt.toStdString() << "'\n";
    }

    delete bar;
    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    std::cout.flush();
    return g_failures == 0 ? 0 : 1;
}
