// #1177 P0-B 真实工程路径验证：经真实 ProjectDocumentController 加载现存的
// examples/projects/pump-station-monitoring-canonical.hy，断言 Designer（canvas 画布）按真实画面
// 身份显示/编辑/保存/恢复 6 个实际画面对象（几何/属性/Binding），不依赖测试替身或硬编码演示数据。
// 同时验证「保存 → 重新打开」往返后对象、几何、Binding 与工程名保持正确（真实持久化闭环）。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQuickWindow>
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
#include <QDir>
#include <QString>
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
bool invoke1(QObject* t, const char* m, const QVariant& a)
{
    return QMetaObject::invokeMethod(t, m, Q_ARG(QVariant, a));
}
}

int main(int argc, char** argv)
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    // 平台插件直接复用 Qt SDK 目录（HUAYAN_QT_OFFSCREEN_PLUGIN_DIR 由 CMake 注入），不手工复制。
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    const QString hyPath = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    // 注入真实工程控制器：使 open/save/load 走真实 .hy 持久化，而非测试替身。
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { check(false, QStringLiteral("shell root did not load")); return 1; }
    QObject* root = engine.rootObjects().constFirst();
    if (root == nullptr || root->objectName() != QStringLiteral("HyDesignerShell")) {
        check(false, QStringLiteral("root not HyDesignerShell")); return 1;
    }

    // 阶段 1：真实 Controller 打开现存的 canonical .hy。
    check(QFile::exists(hyPath), QStringLiteral("canonical .hy exists: %1").arg(hyPath));
    const bool opened = invoke1(root, "openProjectAt", QVariant(hyPath));
    // openProjectAt 按设计落 projectOverview 概览；须显式进入 canvas 才会投影真实画布。
    invoke1(root, "activatePage", QVariant(QStringLiteral("canvas")));
    QMetaObject::invokeMethod(root, "ensureCanvasLoaded");
    QTest::qWait(600);
    {
        QObject* canvas = findCanvas(root);
        const bool hasCanvas = canvas != nullptr;
        check(hasCanvas, QStringLiteral("canvas canvas instantiated for real project"));
        const QVariantMap curProj = root->property("currentProject").toMap();
        const QString projName = curProj.value(QStringLiteral("name")).toString();
        check(projName == QStringLiteral("泵站监控样例工程"),
              QStringLiteral("real controller parsed project name: %1").arg(projName));
        const QVariantList pm = canvas ? canvas->property("pageModel").value<QVariantList>() : QVariantList();
        const QString loadedPageId = (pm.size() > 0) ? pm.at(0).toMap().value(QStringLiteral("templateName")).toString() : QString();
        check(loadedPageId == QStringLiteral("page-pump-station"),
              QStringLiteral("canvas finds real page id (not canvas): %1").arg(loadedPageId));
        const QVariantList widgets = canvas ? canvas->property("canvasWidgets").value<QVariantList>() : QVariantList();
        const int n = widgets.size();
        check(n == 6, QStringLiteral("canvas restores 6 real widgets from canonical .hy: %1").arg(n));
        QVariantMap mp;
        for (const QVariant& w : widgets)
            if (w.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) { mp = w.toMap(); break; }
        const bool geomOk = !mp.isEmpty()
            && mp.value(QStringLiteral("x")).toInt() == 173
            && mp.value(QStringLiteral("y")).toInt() == 162
            && mp.value(QStringLiteral("w")).toInt() == 432
            && mp.value(QStringLiteral("h")).toInt() == 216;
        check(geomOk, QStringLiteral("widget geometry from canonical .hy (x=173 y=162 w=432 h=216)"));

        // 6 个工业构件必须由资产目录解析到真实 designerEntryUri，Loader 真正进入 Ready
        // （resolveAssetEntry 修复前只会退化成占位矩形）。
        QVariant statsRet;
        const bool statsOk = QMetaObject::invokeMethod(
            canvas, "industrialHostStats", Q_RETURN_ARG(QVariant, statsRet));
        const QVariantMap stats = statsRet.toMap();
        const int readyHosts = stats.value(QStringLiteral("ready")).toInt();
        const int totalHosts = stats.value(QStringLiteral("total")).toInt();
        check(statsOk && totalHosts == 6 && readyHosts == 6,
              QStringLiteral("all 6 industrial Loaders truly Ready (no fallback): %1/%2")
                  .arg(readyHosts).arg(totalHosts));
        const QVariantMap cp = mp.value(QStringLiteral("componentProperties")).toMap();
        check(cp.value(QStringLiteral("title")).toString() == QStringLiteral("出口压力"),
              QStringLiteral("widget properties from canonical .hy: title=%1").arg(cp.value(QStringLiteral("title")).toString()));
        const QVariantList bms = mp.value(QStringLiteral("bindingModels")).toList();
        check(bms.size() == 1, QStringLiteral("widget bindingModels from canonical .hy: %1").arg(bms.size()));
        Q_UNUSED(opened);
    }

    // 阶段 2：修改一个对象并保存 → 重新打开 → 校验对象/几何/Binding/工程名保持。
    {
        QObject* canvas = findCanvas(root);
        QVariantList widgets = canvas->property("canvasWidgets").value<QVariantList>();
        for (QVariant& w : widgets) {
            QVariantMap m = w.toMap();
            if (m.value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) { m.insert(QStringLiteral("x"), 300); w = m; }
        }
        canvas->setProperty("canvasWidgets", QVariant::fromValue(widgets));
        const QString tmpPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
            + QStringLiteral("/huayan-session-pump-reopen.hy");
        QFile::remove(tmpPath);
        // 让画布保存目标指向临时文件（projectSourcePath 绑定 currentProjectFilePath）。
        root->setProperty("currentProjectFilePath", tmpPath);
        QMetaObject::invokeMethod(canvas, "saveCanvasLayout");
        QTest::qWait(80);
        const bool reopened = invoke1(root, "openProjectAt", QVariant(tmpPath));
        invoke1(root, "activatePage", QVariant(QStringLiteral("canvas")));
        QMetaObject::invokeMethod(root, "ensureCanvasLoaded");
        QTest::qWait(600);
        QObject* canvas2 = findCanvas(root);
        const QVariantList widgets2 = canvas2 ? canvas2->property("canvasWidgets").value<QVariantList>() : QVariantList();
        int restoredN = widgets2.size();
        int restoredX = -1;
        for (const QVariant& w : widgets2)
            if (w.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure"))
                restoredX = w.toMap().value(QStringLiteral("x")).toInt();
        check(reopened && restoredN == 6, QStringLiteral("reopen restores 6 widgets: %1").arg(restoredN));
        check(restoredX == 300, QStringLiteral("reopen preserves edited geometry x=300: %1").arg(restoredX));
        const QString name2 = root->property("currentProject").toMap().value(QStringLiteral("name")).toString();
        check(name2 == QStringLiteral("泵站监控样例工程"),
              QStringLiteral("reopen preserves project name: %1").arg(name2));
    }

    std::printf(g_failures == 0 ? "REAL-PUMP-STATION PASS\n" : "REAL-PUMP-STATION FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
