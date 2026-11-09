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

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    std::cout.flush();
    return g_failures == 0 ? 0 : 1;
}
