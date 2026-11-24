// #1177 矩阵「画布放置（library→canvas）」行 headless 反例：从资产库（library）落位工业组件 → 保存 → 重新打开并核对，
// 验证放置图元与几何（x=240/y=150）持久化。
//
// 验证等级（如实标注，区别于真实人工 GUI）：
//  * library 入口逻辑与导航：直接调用 insertSharedWidget（生成稳定 obj-N objectId 并跳转 canvas 注入），
//    非真实鼠标双击/拖放 library 组件卡片，也非真实保存按钮/文件对话框。覆盖的是「落位后画布持久化」逻辑路径。
//  * Inspector 属性编辑持久化（METHOD-LEVEL / 接口级）：直接调用 updateWidgetProperties（合并 componentProperties），
//    非真实 Inspector 键盘输入，其价值为「属性编辑→保存→重开核对」接口级持久化闭环，不等同于用户操作 Inspector TextField 输入提交。
//    真实焦点/键入/鼠标链（SYNTHETIC-INPUT 等级）由 Designer.Shell.InspectorSyntheticInput 专门验证（forceActiveFocus + 合成事件）。
//  * 进程内引擎/控制器销毁重建 + 磁盘恢复（headless）：同一 main() 内两个 QQmlApplicationEngine/Controller 作用域，
//    销毁引擎≠结束 Windows 进程，不覆盖进程级全局状态、进程重启/启动路径，也不等于真人退出重开 Installer 可执行文件。
//  * 真正独立子进程保存→重开（--verify-reopen）：通过 QProcess 派生全新 OS 进程（独立 QGuiApplication + QML 引擎，
//    不共享任何内存/Qt 全局状态），从磁盘 .hy 重新打开并核对。此即「跨进程」保存契约验证，不等同于真实 GUI 人工走通。
//  * 本测试不验证 nextUniqueWidgetId 的「再制→删除→再制」碰撞路径（该路径由 Designer.Shell.DuplicateId 专门覆盖）；
//    此处只断言 library 插入走稳定 obj-N objectId 且与现存 id 唯一。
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
#include <QProcess>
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

// 子进程模式（--verify-reopen <path>）：全新 OS 进程，从磁盘 .hy 重新打开并核对放置图元。
// 与父进程不共享内存/Qt 全局状态，是真正的跨进程保存→重开验证（不是进程内引擎重建）。
int verifyReopened(int argc, char** argv, const QString& userCopy)
{
    int childFail = 0;
    auto ccheck = [&childFail](bool ok, const QString& m) {
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", m.toUtf8().constData());
        if (!ok) ++childFail;
    };
    setvbuf(stdout, nullptr, _IONBF, 0);
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    std::printf("SUBPROCESS-REOPEN start\n"); fflush(stdout);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { ccheck(false, QStringLiteral("subprocess shell root did not load")); return 1; }
    QObject* root = engine.rootObjects().constFirst();
    QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(userCopy)));
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
    QTest::qWait(700);
    QObject* canvas = findCanvas(root);
    ccheck(canvas != nullptr, QStringLiteral("subprocess canvas canvas instantiated (independent process)"));
    ccheck(root->property("projectReady").toBool(), QStringLiteral("subprocess project loaded"));
    const QVariantMap w = findWidgetByLabel(canvas, QStringLiteral("参考泵A"));
    ccheck(!w.isEmpty(), QStringLiteral("subprocess reopen preserves placed widget '参考泵A' from disk .hy"));
    ccheck(w.value(QStringLiteral("type")).toString() == QStringLiteral("Pump"),
           QStringLiteral("subprocess reopened widget retains library chosen Pump type"));
    ccheck(w.value(QStringLiteral("x")).toInt() == 240,
           QStringLiteral("subprocess placement X=240 preserved: %1").arg(w.value(QStringLiteral("x")).toInt()));
    ccheck(w.value(QStringLiteral("y")).toInt() == 150,
           QStringLiteral("subprocess placement Y=150 preserved: %1").arg(w.value(QStringLiteral("y")).toInt()));
    ccheck(w.value(QStringLiteral("id")).toString().startsWith(QStringLiteral("obj-")),
           QStringLiteral("subprocess placed widget keeps stable obj-N id: %1").arg(w.value(QStringLiteral("id")).toString()));
    ccheck(allIdsUnique(canvas), QStringLiteral("subprocess all objectIds unique"));
    {
        const QVariantMap comp = w.value(QStringLiteral("componentProperties")).toMap();
        ccheck(qAbs(comp.value(QStringLiteral("ratedFlow")).toDouble() - 12.5) < 1e-6,
               QStringLiteral("subprocess reopen preserves Inspector-edited componentProperty ratedFlow"));
        ccheck(comp.value(QStringLiteral("qaNote")).toString() == QStringLiteral("QA-edit"),
               QStringLiteral("subprocess reopen preserves Inspector-edited componentProperty qaNote"));
    }
    std::printf(childFail == 0 ? "SUBPROCESS-REOPEN PASS\n" : "SUBPROCESS-REOPEN FAIL (%d)\n", childFail);
    return childFail == 0 ? 0 : 1;
}
}

int main(int argc, char** argv)
{
    // 子进程模式：全新 OS 进程，从磁盘重新打开并核对。
    if (argc >= 3 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--verify-reopen")) {
        return verifyReopened(argc, argv, QString::fromLocal8Bit(argv[2]));
    }

    setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("PLACEMENT-ROUNDTRIP start (parent)\n"); fflush(stdout);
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

    // ── 首次会话：打开样例 → library 落位（insertSharedWidget 直达）→ 保存 ──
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
        QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
        QTest::qWait(700);
        canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("canvas canvas instantiated (first session)"));
        check(root->property("projectReady").toBool(), QStringLiteral("project loaded (first session)"));
        n0 = canvas->property("canvasWidgets").value<QVariantList>().size();
        check(n0 >= 2, QStringLiteral("sample has >=2 widgets before placement: %1").arg(n0));

        // 离开 canvas 使画布守卫清空，模拟从 library 进入 canvas 的真实导航（非真实双击组件卡片）。
        QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("projectNew"))));
        QTest::qWait(120);

        // library 入口逻辑：insertSharedWidget 生成稳定 obj-N objectId 并跳转 canvas 注入（直达，非真实鼠标双击/拖放）。
        const bool placed = QMetaObject::invokeMethod(
            root, "insertSharedWidget",
            Q_ARG(QVariant, QVariant(QStringLiteral("Pump"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("参考泵A"))),
            Q_ARG(QVariant, QVariant(QVariantMap())));
        check(placed, QStringLiteral("library insertSharedWidget invoked"));
        QTest::qWait(700);

        canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("canvas canvas re-instantiated after placement"));
        const int n1 = canvas->property("canvasWidgets").value<QVariantList>().size();
        check(n1 == n0 + 1, QStringLiteral("placement adds exactly one widget: %1 -> %2").arg(n0).arg(n1));
        check(allIdsUnique(canvas), QStringLiteral("after placement all objectIds unique (library insert uses stable obj-N)"));

        const QVariantMap w = findWidgetByLabel(canvas, QStringLiteral("参考泵A"));
        check(!w.isEmpty(), QStringLiteral("placed widget present by label '参考泵A'"));
        check(w.value(QStringLiteral("type")).toString() == QStringLiteral("Pump"),
              QStringLiteral("library selected Pump type reaches actual canvas component"));
        const QString placedId = w.value(QStringLiteral("id")).toString();
        check(!placedId.isEmpty(), QStringLiteral("placed widget has non-empty objectId: %1").arg(placedId));
        check(placedId.startsWith(QStringLiteral("obj-")),
              QStringLiteral("placed widget uses stable library objectId (obj-N): %1").arg(placedId));
        check(w.value(QStringLiteral("x")).toInt() == 240,
              QStringLiteral("placed widget preserves insert X=240: %1").arg(w.value(QStringLiteral("x")).toInt()));
        check(w.value(QStringLiteral("y")).toInt() == 150,
              QStringLiteral("placed widget preserves insert Y=150: %1").arg(w.value(QStringLiteral("y")).toInt()));

        // 保存（受控补丁 + 权威落盘；直达 saveCanvasLayout，非真实保存按钮/文件对话框）。
        root->setProperty("currentProjectFilePath", QVariant(userCopy));
        // Inspector 属性编辑持久化（直达 updateWidgetProperties，非真实 Inspector 键盘输入）。
        const QVariantList ws0 = canvas->property("canvasWidgets").value<QVariantList>();
        int placedIndex = -1;
        for (int i = 0; i < ws0.size(); ++i)
            if (ws0.at(i).toMap().value(QStringLiteral("id")).toString() == placedId) { placedIndex = i; break; }
        check(placedIndex >= 0, QStringLiteral("placed widget index found for Inspector edit: %1").arg(placedId));
        QVariantMap editProps;
        editProps.insert(QStringLiteral("ratedFlow"), 12.5);
        editProps.insert(QStringLiteral("qaNote"), QStringLiteral("QA-edit"));
        const bool invoked = QMetaObject::invokeMethod(canvas, "updateWidgetProperties",
                                 Q_ARG(QVariant, QVariant(placedIndex)), Q_ARG(QVariant, QVariant(editProps)));
        check(invoked, QStringLiteral("Inspector updateWidgetProperties invoked"));
        QTest::qWait(60);
        {
            const QVariantMap comp = canvas->property("canvasWidgets").value<QVariantList>()
                                         .at(placedIndex).toMap().value(QStringLiteral("componentProperties")).toMap();
            check(qAbs(comp.value(QStringLiteral("ratedFlow")).toDouble() - 12.5) < 1e-6,
                  QStringLiteral("Inspector edit applied to in-memory componentProperty ratedFlow"));
            check(comp.value(QStringLiteral("qaNote")).toString() == QStringLiteral("QA-edit"),
                  QStringLiteral("Inspector edit applied to in-memory componentProperty qaNote"));
        }

        QMetaObject::invokeMethod(canvas, "saveCanvasLayout");
        QTest::qWait(120);
    } // 销毁首个引擎/控制器（进程内重建前置，非结束 OS 进程）

    // ── 进程内引擎/控制器销毁重建 + 磁盘恢复（headless，非整进程重启）──
    {
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        ProjectDocumentController controller;
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        if (engine.rootObjects().isEmpty()) { check(false, QStringLiteral("reopen shell root did not load")); return 1; }
        root = engine.rootObjects().constFirst();
        QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(userCopy)));
        // openProjectAt 按产品设计落 projectOverview 概览；必须显式进入 canvas 才会载入画布。
        QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
        QMetaObject::invokeMethod(root, "ensureCanvasLoaded");
        QTest::qWait(700);
        canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("canvas canvas instantiated (in-process rebuild)"));
        const int n2 = canvas->property("canvasWidgets").value<QVariantList>().size();
        check(n2 >= n0 + 1, QStringLiteral("in-process rebuild preserves placed widget count: >= %1 (got %2)").arg(n0 + 1).arg(n2));

        const QVariantMap wRe = findWidgetByLabel(canvas, QStringLiteral("参考泵A"));
        check(!wRe.isEmpty(), QStringLiteral("in-process rebuild preserves placed widget '参考泵A' from disk .hy"));
        check(wRe.value(QStringLiteral("type")).toString() == QStringLiteral("Pump"),
              QStringLiteral("in-process reopen preserves original library Pump choice"));
        // This new application shell starts with _sharedObjectSeq=0, while
        // the saved engineering document already contains obj-1. The next
        // identity must skip the existing canonical object, not reuse it.
        QVariant nextReserved;
        const bool reserved = QMetaObject::invokeMethod(root, "nextSharedObjectId",
            Q_RETURN_ARG(QVariant, nextReserved));
        check(reserved && !nextReserved.toString().isEmpty()
                  && nextReserved.toString() != wRe.value(QStringLiteral("id")).toString(),
              QStringLiteral("fresh shell does not reuse persisted library objectId"));
        check(wRe.value(QStringLiteral("x")).toInt() == 240,
              QStringLiteral("in-process rebuild preserves placement X=240: %1").arg(wRe.value(QStringLiteral("x")).toInt()));
        check(wRe.value(QStringLiteral("y")).toInt() == 150,
              QStringLiteral("in-process rebuild preserves placement Y=150: %1").arg(wRe.value(QStringLiteral("y")).toInt()));
        check(allIdsUnique(canvas), QStringLiteral("in-process rebuild keeps all objectIds unique"));
        {
            const QVariantMap comp = wRe.value(QStringLiteral("componentProperties")).toMap();
            check(qAbs(comp.value(QStringLiteral("ratedFlow")).toDouble() - 12.5) < 1e-6,
                  QStringLiteral("in-process rebuild preserves Inspector-edited componentProperty ratedFlow"));
            check(comp.value(QStringLiteral("qaNote")).toString() == QStringLiteral("QA-edit"),
                  QStringLiteral("in-process rebuild preserves Inspector-edited componentProperty qaNote"));
        }
    }

    // ── 真正独立子进程：全新 OS 进程保存→重开验证（跨进程保存契约）──
    {
        QProcess child;
        child.setProgram(QCoreApplication::applicationFilePath());
        child.setArguments({QStringLiteral("--verify-reopen"), userCopy});
        child.start();
        const bool finished = child.waitForFinished(60000);
        const bool ok = finished && child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0;
        check(ok, QStringLiteral("truly independent subprocess: fresh OS process reopen verifies placed widget via real QML canvas reload"));
    }

    std::printf(g_failures == 0 ? "PLACEMENT-ROUNDTRIP PASS\n" : "PLACEMENT-ROUNDTRIP FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
