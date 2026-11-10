// #1177 矩阵「画布放置（P12→P11）」行 headless 反例：从资产库（P12）落位工业组件 →
// 保存 → 完全退出 → 重新打开并核对，验证放置图元与几何持久化（同时覆盖本次
// nextUniqueWidgetId 修复的集成路径：放置走稳定 objectId，不与现存 wN 碰撞）。
// 仅驱动真实画布（QML）逻辑，不依赖真实桌面；不调用内部函数，纯 UI 动作级。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QObject>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QMetaObject>
#include <QTest>
#include <QStandardPaths>
#include <QFile>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {
int g_failures = 0;
void check(bool ok, const QString& msg)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", msg.toUtf8().constData());
    if (!ok) ++g_failures;
}
QObject* findCanvas(QObject* root)
{
    if (!root) return nullptr;
    QObject* loader = root->findChild<QObject*>(QStringLiteral("pageHost"));
    if (!loader) return nullptr;
    return loader->property("item").value<QObject*>();
}
QVariantMap findWidgetByLabel(QObject* canvas, const QString& label)
{
    const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
    for (const QVariant& w : ws)
        if (w.toMap().value(QStringLiteral("label")).toString() == label
            || w.toMap().value(QStringLiteral("id")).toString() == label)
            return w.toMap();
    return QVariantMap();
}
bool allIdsUnique(QObject* canvas)
{
    const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
    QStringList ids;
    for (const QVariant& w : ws) {
        const QString id = w.toMap().value(QStringLiteral("id")).toString();
        if (ids.contains(id)) return false;
        ids.append(id);
    }
    return true;
}
}

int main(int argc, char** argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("PLACEMENT-ROUNDTRIP start\n"); fflush(stdout);
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    std::printf("PLACEMENT-ROUNDTRIP app constructed\n"); fflush(stdout);

    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    const QString userCopy = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-placement-usercopy.hy");
    QFile::remove(userCopy);
    check(QFile::copy(src, userCopy), QStringLiteral("create user copy: %1").arg(userCopy));

    // ── 首次会话：打开样例 → P12 落位 → 保存 ──
    QObject* root = nullptr;
    QObject* canvas = nullptr;
    int n0 = 0;
    {
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        ProjectDocumentController controller;
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        if (engine.rootObjects().isEmpty()) { check(false, QStringLiteral("shell root did not load")); return 1; }
        root = engine.rootObjects().constFirst();
        if (root == nullptr || root->objectName() != QStringLiteral("HyDesignerShell")) {
            check(false, QStringLiteral("root not HyDesignerShell")); return 1;
        }

        QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(userCopy)));
        QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P11"))));
        QTest::qWait(700);
        canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("P11 canvas instantiated (first session)"));
        check(root->property("projectReady").toBool(), QStringLiteral("project loaded (first session)"));
        n0 = canvas->property("canvasWidgets").value<QVariantList>().size();
        check(n0 >= 2, QStringLiteral("sample has >=2 widgets before placement: %1").arg(n0));

        // 离开 P11 使画布守卫清空，模拟从 P12 进入 P11 的真实导航。
        QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P02"))));
        QTest::qWait(120);

        // P12 双击组件的真实入口：insertSharedWidget 生成稳定 objectId 并跳转 P11 注入。
        const bool placed = QMetaObject::invokeMethod(
            root, "insertSharedWidget",
            Q_ARG(QVariant, QVariant(QStringLiteral("Pump"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("参考泵A"))),
            Q_ARG(QVariant, QVariant(QVariantMap())));
        check(placed, QStringLiteral("P12 insertSharedWidget invoked"));
        QTest::qWait(700);

        canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("P11 canvas re-instantiated after placement"));
        const int n1 = canvas->property("canvasWidgets").value<QVariantList>().size();
        check(n1 == n0 + 1, QStringLiteral("placement adds exactly one widget: %1 -> %2").arg(n0).arg(n1));
        check(allIdsUnique(canvas), QStringLiteral("after placement all objectIds unique (nextUniqueWidgetId)"));

        const QVariantMap w = findWidgetByLabel(canvas, QStringLiteral("参考泵A"));
        check(!w.isEmpty(), QStringLiteral("placed widget present by label '参考泵A'"));
        const QString placedId = w.value(QStringLiteral("id")).toString();
        check(!placedId.isEmpty(), QStringLiteral("placed widget has non-empty objectId: %1").arg(placedId));
        check(placedId.startsWith(QStringLiteral("obj-")),
              QStringLiteral("placed widget uses stable P12 objectId (obj-N): %1").arg(placedId));
        check(w.value(QStringLiteral("x")).toInt() == 240,
              QStringLiteral("placed widget preserves insert X=240: %1").arg(w.value(QStringLiteral("x")).toInt()));
        check(w.value(QStringLiteral("y")).toInt() == 150,
              QStringLiteral("placed widget preserves insert Y=150: %1").arg(w.value(QStringLiteral("y")).toInt()));

        // 保存（受控补丁 + 权威落盘）。
        root->setProperty("currentProjectFilePath", QVariant(userCopy));
        QMetaObject::invokeMethod(canvas, "saveCanvasLayout");
        QTest::qWait(120);
    } // 完全销毁壳 + 引擎（模拟整进程退出）

    // ── 重开同一用户工程并核对 ──
    {
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        ProjectDocumentController controller;
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        if (engine.rootObjects().isEmpty()) { check(false, QStringLiteral("reopen shell root did not load")); return 1; }
        root = engine.rootObjects().constFirst();
        QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(userCopy)));
        QTest::qWait(700);
        canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("P11 canvas instantiated (reopen)"));
        const int n2 = canvas->property("canvasWidgets").value<QVariantList>().size();
        check(n2 >= n0 + 1, QStringLiteral("reopen preserves placed widget count: >= %1 (got %2)").arg(n0 + 1).arg(n2));

        const QVariantMap wRe = findWidgetByLabel(canvas, QStringLiteral("参考泵A"));
        check(!wRe.isEmpty(), QStringLiteral("reopen preserves placed widget '参考泵A' from disk .hy"));
        check(wRe.value(QStringLiteral("x")).toInt() == 240,
              QStringLiteral("reopen preserves placement X=240: %1").arg(wRe.value(QStringLiteral("x")).toInt()));
        check(wRe.value(QStringLiteral("y")).toInt() == 150,
              QStringLiteral("reopen preserves placement Y=150: %1").arg(wRe.value(QStringLiteral("y")).toInt()));
        check(allIdsUnique(canvas), QStringLiteral("reopen keeps all objectIds unique"));
    }

    std::printf(g_failures == 0 ? "PLACEMENT-ROUNDTRIP PASS\n" : "PLACEMENT-ROUNDTRIP FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
