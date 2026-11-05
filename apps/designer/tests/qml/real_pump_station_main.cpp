// #1177 P0-B 真实工程路径验证：经真实 ProjectDocumentController 加载现存的
// examples/projects/pump-station-monitoring-canonical.hy，断言 Designer（P11 画布）按真实画面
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
    QTest::qWait(600);
    {
        QObject* canvas = findCanvas(root);
        const bool hasCanvas = canvas != nullptr;
        check(hasCanvas, QStringLiteral("P11 canvas instantiated for real project"));
        const QVariantMap curProj = root->property("currentProject").toMap();
        const QString projName = curProj.value(QStringLiteral("name")).toString();
        check(projName == QStringLiteral("泵站监控样例工程"),
              QStringLiteral("real controller parsed project name: %1").arg(projName));
        const QVariantList pm = canvas ? canvas->property("pageModel").value<QVariantList>() : QVariantList();
        const QString loadedPageId = (pm.size() > 0) ? pm.at(0).toMap().value(QStringLiteral("templateName")).toString() : QString();
        check(loadedPageId == QStringLiteral("page-pump-station"),
              QStringLiteral("P11 finds real page id (not P11): %1").arg(loadedPageId));
        const QVariantList widgets = canvas ? canvas->property("canvasWidgets").value<QVariantList>() : QVariantList();
        const int n = widgets.size();
        check(n == 6, QStringLiteral("P11 restores 6 real widgets from canonical .hy: %1").arg(n));
        QVariantMap mp;
        for (const QVariant& w : widgets)
            if (w.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) { mp = w.toMap(); break; }
        const bool geomOk = !mp.isEmpty()
            && mp.value(QStringLiteral("x")).toInt() == 96
            && mp.value(QStringLiteral("y")).toInt() == 90
            && mp.value(QStringLiteral("w")).toInt() == 240
            && mp.value(QStringLiteral("h")).toInt() == 120;
        check(geomOk, QStringLiteral("widget geometry from canonical .hy (x=96 y=90 w=240 h=120)"));
        const QVariantMap cp = mp.value(QStringLiteral("componentProperties")).toMap();
        check(cp.value(QStringLiteral("title")).toString() == QStringLiteral("出口压力"),
              QStringLiteral("widget properties from canonical .hy: title=%1").arg(cp.value(QStringLiteral("title")).toString()));
        const QVariantList bms = mp.value(QStringLiteral("bindingModels")).toList();
        check(bms.size() == 1, QStringLiteral("widget bindingModels from canonical .hy: %1").arg(bms.size()));
        // #1177 展示闭环：6 个工业图元必须绑定到真实 QML 预览构件（而非 fallback 占位矩形）。
        int realAssets = 0;
        for (const QVariant& w : widgets) {
            const QVariantMap m = w.toMap();
            if (m.value(QStringLiteral("fromAssetCatalog")).toBool()
                    && m.value(QStringLiteral("designerEntryUri")).toString().startsWith(QStringLiteral("qrc:/huayan/designer/components/Industrial")))
                ++realAssets;
        }
        check(realAssets == 6, QStringLiteral("P11 renders 6 real industrial QML components (not fallback): %1").arg(realAssets));
        // 逐个检查 DesignerComponentHost 的 Loader 真正进入 Ready（QRC import 成功），
        // 而非回退到占位矩形。ready 是该组件对外暴露的只读属性。
        QVariant statsRet;
        const bool statsOk = QMetaObject::invokeMethod(canvas, "industrialHostStats", Q_RETURN_ARG(QVariant, statsRet));
        const QVariantMap stats = statsRet.toMap();
        const int readyHosts = stats.value(QStringLiteral("ready")).toInt();
        const int totalHosts = stats.value(QStringLiteral("total")).toInt();
        check(statsOk && totalHosts == 6 && readyHosts == 6,
              QStringLiteral("industrial component Loaders all Ready (no fallback): %1/%2").arg(readyHosts).arg(totalHosts));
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
            + QStringLiteral("/huayan-p0b-pump-reopen.hy");
        QFile::remove(tmpPath);
        // 让画布保存目标指向临时文件（projectSourcePath 绑定 currentProjectFilePath）。
        root->setProperty("currentProjectFilePath", tmpPath);
        QMetaObject::invokeMethod(canvas, "saveCanvasLayout");
        QTest::qWait(80);
        const bool reopened = invoke1(root, "openProjectAt", QVariant(tmpPath));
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

    // 阶段 3：Human 5 步闭环（无头等价路径）：右侧检查器改属性/位置/尺寸/颜色 →
    // 绑定模拟点位 → 保存 → 重新打开 → 核对全部恢复。走生产函数，不直接改属性桩。
    {
        const QString tmpPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
            + QStringLiteral("/huayan-showcase-roundtrip.hy");
        QFile::remove(tmpPath);
        QObject* canvas = findCanvas(root);
        // 模拟 Human 在画布点选图元：MouseArea.onPressed 会同时设置画布 selectedWidgetIndex
        // 与壳 selectedObjectId，缺一不可（检查器按 selectedWidgetIndex 写回）。
        int selectedIdx = -1;
        const QVariantList beforeClick = canvas->property("canvasWidgets").value<QVariantList>();
        for (int i = 0; i < beforeClick.size(); ++i)
            if (beforeClick.at(i).toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) { selectedIdx = i; break; }
        canvas->setProperty("selectedWidgetIndex", selectedIdx);
        QMetaObject::invokeMethod(canvas, "applyWidgetSelection");
        root->setProperty("selectedObjectId", QStringLiteral("metric-pressure"));
        QMetaObject::invokeMethod(root, "applyInspectorEdit",
            Q_ARG(QVariant, QVariant(QStringLiteral("label"))), Q_ARG(QVariant, QVariant(QStringLiteral("出口压力-演示"))));
        QMetaObject::invokeMethod(root, "applyInspectorEdit",
            Q_ARG(QVariant, QVariant(QStringLiteral("x"))), Q_ARG(QVariant, QVariant(420)));
        QMetaObject::invokeMethod(root, "applyInspectorEdit",
            Q_ARG(QVariant, QVariant(QStringLiteral("w"))), Q_ARG(QVariant, QVariant(280)));
        QMetaObject::invokeMethod(root, "applyInspectorEdit",
            Q_ARG(QVariant, QVariant(QStringLiteral("status"))), Q_ARG(QVariant, QVariant(QStringLiteral("warning"))));
        QMetaObject::invokeMethod(root, "applyInspectorEdit",
            Q_ARG(QVariant, QVariant(QStringLiteral("color"))), Q_ARG(QVariant, QVariant(QStringLiteral("#D88700"))));
        QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
            Q_ARG(QVariant, QVariant(QStringLiteral("pressure"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
            Q_ARG(QVariant, QVariant()));
        const QVariantList edited = canvas->property("canvasWidgets").value<QVariantList>();
        QVariantMap em;
        for (const QVariant& w : edited)
            if (w.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) { em = w.toMap(); break; }
        // updateWidgetPos 会把位置吸附到画布网格（产品既有行为），断言按网格计算期望值。
        const int grid = canvas->property("canvasGridSize").toInt();
        const int expectedX = grid > 0 ? (int(qRound(420.0 / grid)) * grid) : 420;
        const bool editVisible = em.value(QStringLiteral("label")).toString() == QStringLiteral("出口压力-演示")
            && em.value(QStringLiteral("x")).toInt() == expectedX
            && em.value(QStringLiteral("w")).toInt() == 280
            && em.value(QStringLiteral("componentProperties")).toMap().value(QStringLiteral("status")).toString() == QStringLiteral("warning");
        check(editVisible, QStringLiteral("Inspector edits take visible effect on canvas widget: label=%1 x=%2 (expect %3) w=%4 status=%5")
              .arg(em.value(QStringLiteral("label")).toString()).arg(em.value(QStringLiteral("x")).toInt()).arg(expectedX)
              .arg(em.value(QStringLiteral("w")).toInt())
              .arg(em.value(QStringLiteral("componentProperties")).toMap().value(QStringLiteral("status")).toString()));

        root->setProperty("currentProjectFilePath", tmpPath);
        QMetaObject::invokeMethod(root, "saveActivePage");
        QTest::qWait(120);
        const bool reopened = invoke1(root, "openProjectAt", QVariant(tmpPath));
        QTest::qWait(600);
        const QVariantList after = findCanvas(root)->property("canvasWidgets").value<QVariantList>();
        QVariantMap am;
        for (const QVariant& w : after)
            if (w.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) { am = w.toMap(); break; }
        const bool restored = reopened && am.value(QStringLiteral("label")).toString() == QStringLiteral("出口压力-演示")
            && am.value(QStringLiteral("x")).toInt() == expectedX
            && am.value(QStringLiteral("w")).toInt() == 280
            && am.value(QStringLiteral("color")).toString() == QStringLiteral("#D88700")
            && am.value(QStringLiteral("componentProperties")).toMap().value(QStringLiteral("status")).toString() == QStringLiteral("warning");
        check(restored, QStringLiteral("save/reopen restores Inspector edits: reopened=%1 label=%2 x=%3 w=%4 color=%5 status=%6")
              .arg(reopened).arg(am.value(QStringLiteral("label")).toString()).arg(am.value(QStringLiteral("x")).toInt())
              .arg(am.value(QStringLiteral("w")).toInt()).arg(am.value(QStringLiteral("color")).toString())
              .arg(am.value(QStringLiteral("componentProperties")).toMap().value(QStringLiteral("status")).toString()));
        bool bindingRestored = false;
        const QVariantList rbm = am.value(QStringLiteral("bindingModels")).toList();
        for (const QVariant& b : rbm) {
            const QVariantMap m = b.toMap();
            if (m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("pressure")
                    && m.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value"))
                bindingRestored = true;
        }
        check(bindingRestored, QStringLiteral("save/reopen restores simulated Tag binding pressure->value"));
    }

    std::printf(g_failures == 0 ? "REAL-PUMP-STATION PASS\n" : "REAL-PUMP-STATION FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
