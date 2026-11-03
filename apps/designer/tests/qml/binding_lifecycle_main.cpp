// #1177 ENG-P0 失败反例 + 修复验证：P15 Binding 完整生命周期。
// 经真实 ProjectDocumentController + 真实 P11 画布（非测试替身）走通：
//   新增 → 保存 → 重开（同进程模拟重开，等价真实 .hy 往返）
//   修改 sourceRef → 保存 → 重开
//   解除绑定 → 保存 → 重开（必须不恢复已解除实例绑定）
//   两个对象分别绑定同一 targetProperty（互不串台）
//   既有 BindingModel 稳定 id 保真（bm.pressure 跨保存不变）
// 注意：本测试为 offscreen headless（QT_QPA_PLATFORM=offscreen），属「同进程模拟重开」，
// 不等于「实际进程退出→新进程打开」或「真实 GUI 操作」；后两者需真实窗口环境，本环境未验证。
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
QVariantMap findWidget(QObject* canvas, const QString& id)
{
    if (!canvas) return QVariantMap();
    const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
    for (const QVariant& w : ws)
        if (w.toMap().value(QStringLiteral("id")).toString() == id) return w.toMap();
    return QVariantMap();
}
QVariantList bindingsOf(QObject* canvas, const QString& id)
{
    return findWidget(canvas, id).value(QStringLiteral("bindingModels")).toList();
}
bool hasBinding(const QVariantList& bms, const QString& tp, const QString& srcRef)
{
    for (const QVariant& b : bms) {
        const QVariantMap m = b.toMap();
        if (m.value(QStringLiteral("targetProperty")).toString() == tp &&
            (srcRef.isEmpty() || m.value(QStringLiteral("sourceRef")).toString() == srcRef))
            return true;
    }
    return false;
}
// 选择对象并经 shell 新增/修改一条绑定（targetProperty 去重覆盖）。
void bind(QObject* root, const QString& oid, const QString& srcRef, const QString& tp)
{
    root->setProperty("selectedObjectId", oid);
    QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
        Q_ARG(QVariant, QVariant(srcRef)),
        Q_ARG(QVariant, QVariant(tp)),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral(""))));
}
void saveAndReopen(QObject* root, QObject* controller, const QString& tmpPath)
{
    root->setProperty("projectSourcePath", tmpPath);
    root->setProperty("currentProjectFilePath", tmpPath);
    QMetaObject::invokeMethod(root, "saveActivePage");
    QTest::qWait(80);
    root->setProperty("selectedObjectId", QString());
    QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(tmpPath)));
    QTest::qWait(600);
}
}

int main(int argc, char** argv)
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    const QString hyPath = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    const QString tmpPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-binding-lifecycle.hy");
    QFile::remove(tmpPath);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { check(false, "shell root did not load"); return 1; }
    QObject* root = engine.rootObjects().constFirst();
    if (root == nullptr || root->objectName() != QStringLiteral("HyDesignerShell")) {
        check(false, "root not HyDesignerShell"); return 1;
    }

    // 载入现存 canonical 工程（metric-pressure 既有 bm.pressure）。
    check(QFile::exists(hyPath), "canonical .hy exists");
    QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(hyPath)));
    QTest::qWait(600);
    {
        QObject* canvas = findCanvas(root);
        const QVariantMap w = findWidget(canvas, QStringLiteral("metric-pressure"));
        check(!w.isEmpty(), "loaded metric-pressure widget");
        const QVariantList bms = w.value(QStringLiteral("bindingModels")).toList();
        check(hasBinding(bms, QStringLiteral("pressure"), QString()),
              "pre-existing bm.pressure retained after load");
    }

    // 1) 新增绑定：motor.status → status
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("motor.status"), QStringLiteral("status"));
    QTest::qWait(20);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("status"), QStringLiteral("motor.status")),
              "P15 add: in-memory binding present (status<-motor.status)");
        check(root->property("projectDirty").toBool(), "P15 add marks projectDirty");
    }
    saveAndReopen(root, &controller, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("status"), QStringLiteral("motor.status")),
              "add->save->reopen: binding restored (status<-motor.status)");
        check(hasBinding(bms, QStringLiteral("pressure"), QString()),
              "add->save->reopen: pre-existing bm.pressure still present");
    }

    // 2) 修改 sourceRef：status <- valve.position
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("valve.position"), QStringLiteral("status"));
    QTest::qWait(20);
    saveAndReopen(root, &controller, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("status"), QStringLiteral("valve.position")),
              "modify->save->reopen: sourceRef updated (status<-valve.position)");
        check(!hasBinding(bms, QStringLiteral("status"), QStringLiteral("motor.status")),
              "modify: old sourceRef gone");
    }

    // 3) 解除绑定：unbind status
    root->setProperty("selectedObjectId", QStringLiteral("metric-pressure"));
    QMetaObject::invokeMethod(root, "unbindTagFromSelectedObject",
        Q_ARG(QVariant, QVariant(QStringLiteral("status"))));
    QTest::qWait(20);
    saveAndReopen(root, &controller, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(!hasBinding(bms, QStringLiteral("status"), QString()),
              "unbind->save->reopen: binding NOT resurrected (status absent)");
        check(hasBinding(bms, QStringLiteral("pressure"), QString()),
              "unbind: other binding (pressure) intact");
    }

    // 4) 两个对象分别绑定同一 targetProperty（value），互不串台
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("tank.level"), QStringLiteral("value"));
    bind(root, QStringLiteral("metric-flow"), QStringLiteral("flow.rate"), QStringLiteral("value"));
    QTest::qWait(20);
    saveAndReopen(root, &controller, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bmA = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        const QVariantList bmB = bindingsOf(canvas, QStringLiteral("metric-flow"));
        check(hasBinding(bmA, QStringLiteral("value"), QStringLiteral("tank.level")),
              "two-objects: metric-pressure value<-tank.level");
        check(hasBinding(bmB, QStringLiteral("value"), QStringLiteral("flow.rate")),
              "two-objects: metric-flow value<-flow.rate (no cross-talk)");
    }

    // 5) 既有 BindingModel 稳定 id 保真
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        bool idOk = false;
        for (const QVariant& b : bms)
            if (b.toMap().value(QStringLiteral("targetProperty")).toString() == QStringLiteral("pressure"))
                idOk = b.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("bm.pressure");
        check(idOk, "existing binding id preserved (bm.pressure) across save/reopen");
    }

    std::printf(g_failures == 0 ? "BINDING-LIFECYCLE PASS\n" : "BINDING-LIFECYCLE FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
