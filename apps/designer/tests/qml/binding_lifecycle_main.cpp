// #1177 ENG-P0 失败反例 + 修复验证：P15 Binding 完整生命周期。
// 经真实 ProjectDocumentController + 真实 P11 画布（非测试替身）走通：
//   新增 → 保存 → 重开（同进程模拟重开，等价真实 .hy 往返）
//   修改 sourceRef → 保存 → 重开
//   解除绑定 → 保存 → 重开（必须不恢复已解除实例绑定）
//   停留在 P15 时主工具栏保存也能持久化（跨页保存）
//   两个对象分别绑定同一 targetProperty（互不串台）
//   已有 BindingModel 稳定 id 保真（bm.pressure 跨保存不变）
//   写入失败保护（失败不清除 dirty、不丢编辑）、连续保存幂等、跨对象负例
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
#include <QMetaType>
#include <QQmlExpression>
#include <QMessageLogContext>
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

// ---- 临时诊断：捕获 Qt/QML 消息（含 QML console.log），可靠输出到 stderr ----
void diagMsgHandler(QtMsgType type, const QMessageLogContext& ctx, const QString& msg)
{
    Q_UNUSED(ctx);
    const char* tag = "QT";
    if (type == QtDebugMsg) tag = "DBG";
    else if (type == QtInfoMsg) tag = "INF";
    else if (type == QtWarningMsg) tag = "WRN";
    else if (type == QtCriticalMsg) tag = "CRT";
    else if (type == QtFatalMsg) tag = "FAT";
    std::printf("[%s] %s\n", tag, msg.toUtf8().constData());
    fflush(stdout);
}

// ---- 临时诊断：判定 canvasWidgets 是真为空还是测试读错 ----
// 方法A：C++ property("canvasWidgets").value<QVariantList>()（与 engineering_helpers.h 同）
// 方法B：QQmlExpression 在画布对象上下文中直接读 canvasWidgets.length / [0].id
// 两路对比：B 有值而 A 为 0 → 测试读取类型转换问题；两路皆 0 → 画布确为空。
void dumpState(QObject* root, QObject* canvas, const char* tag)
{
    const QVariant rawCw = canvas ? canvas->property("canvasWidgets") : QVariant();
    const int metaId = rawCw.metaType().id();
    const char* metaName = rawCw.metaType().name() ? rawCw.metaType().name() : "?";
    const bool valid = rawCw.isValid();
    const bool canConv = rawCw.canConvert<QVariantList>();
    const int cppLen = rawCw.value<QVariantList>().size();

    int exprLen = -2;
    QString expr0Id;
    if (canvas) {
        QQmlContext* ctx = QQmlEngine::contextForObject(canvas);
        if (ctx) {
            QQmlExpression e1(ctx, nullptr, QStringLiteral("canvasWidgets ? canvasWidgets.length : -1"));
            exprLen = e1.evaluate().toInt();
            QQmlExpression e2(ctx, nullptr,
                QStringLiteral("(canvasWidgets && canvasWidgets.length>0) ? canvasWidgets[0].id : ''"));
            expr0Id = e2.evaluate().toString();
        }
    }
    const QVariant activePageId = root->property("activePageId");
    const QVariant projectReady = root->property("projectReady");
    const QVariant canvasLoadedId = root->property("_canvasLoadedProjectId");
    const QVariantMap curProj = root->property("currentProject").toMap();
    const QString curProjId = curProj.value(QStringLiteral("projectId")).toString();
    const QString curProjName = curProj.value(QStringLiteral("name")).toString();
    const QVariant curProjFile = root->property("currentProjectFilePath");
    QObject* loader = root->findChild<QObject*>(QStringLiteral("pageHost"));
    const QVariant phStatus = loader ? loader->property("status") : QVariant();
    QObject* phItem = loader ? loader->property("item").value<QObject*>() : nullptr;
    const QString canvasSrc = canvas ? canvas->property("projectSourcePath").toString() : QString();
    const QString canvasCp = canvas ? canvas->property("canvasProjectPath").toString() : QString();
    const bool canvasHasLoad = canvas ? canvas->metaObject()->indexOfMethod("loadCanvasLayout()") >= 0 : false;
    const int pageModelLen = root->property("pageModel").value<QVariantList>().size();
    const QVariant lastOpenError = root->property("lastOpenError");
    const QVariant canvasStatus = canvas ? canvas->property("statusMessage") : QVariant();

    std::printf("[DIAG %s] cwMeta=%s(%d) valid=%d canConv=%d cppLen=%d exprLen=%d expr0Id=[%s] "
        "activePage=[%s] projReady=%d canvasLoadedId=[%s] curProjId=[%s] curProjName=[%s] curProjFile=[%s] "
        "phStatus=%d phItem=%p canvasSrc=[%s] canvasCp=[%s] canvasHasLoad=%d pageModelLen=%d "
        "lastOpenErr=[%s] canvasStatus=[%s]\n",
        tag, metaName, metaId, valid ? 1 : 0, canConv ? 1 : 0, cppLen, exprLen, expr0Id.toUtf8().constData(),
        activePageId.toString().toUtf8().constData(), projectReady.toBool() ? 1 : 0,
        canvasLoadedId.toString().toUtf8().constData(), curProjId.toUtf8().constData(),
        curProjName.toUtf8().constData(), curProjFile.toString().toUtf8().constData(),
        phStatus.toInt(), (void*)phItem, canvasSrc.toUtf8().constData(), canvasCp.toUtf8().constData(),
        canvasHasLoad ? 1 : 0, pageModelLen, lastOpenError.toString().toUtf8().constData(),
        canvasStatus.toString().toUtf8().constData());
    fflush(stdout);
}
QObject* findCanvas(QObject* root)
{
    if (!root) return nullptr;
    QObject* loader = root->findChild<QObject*>(QStringLiteral("pageHost"));
    if (!loader) return nullptr;
    QObject* it = loader->property("item").value<QObject*>();
    // 仿 engineering_helpers.h::canvasItem：等待 Loader 实例化画布页（pageHost.item 异步就绪）。
    for (int i = 0; i < 80 && it == nullptr; ++i) {
        QTest::qWait(50);
        QCoreApplication::processEvents();
        it = loader->property("item").value<QObject*>();
    }
    return it;
}
// 确保 P11 激活且画布真正载入（重开 / 停留 P15 后画布可能未激活、canvasWidgets 为空）。
// 仿 engineering_helpers.h::openAndLoad + canvasItem：activatePage("P11") → ensureCanvasLoaded →
// 循环等待 canvasWidgets 非空（最长 ~4s），消除「列表空」假阳性。
void ensureCanvasLoaded(QObject* root)
{
    if (!root) return;
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P11"))));
    for (int i = 0; i < 80; ++i) {
        QMetaObject::invokeMethod(root, "ensureCanvasLoaded");
        QTest::qWait(50);
        QCoreApplication::processEvents();
        QObject* c = findCanvas(root);
        if (c && !c->property("canvasWidgets").value<QVariantList>().isEmpty()) return;
    }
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
bool hasBindingId(const QVariantList& bms, const QString& tp, const QString& id)
{
    for (const QVariant& b : bms) {
        const QVariantMap m = b.toMap();
        if (m.value(QStringLiteral("targetProperty")).toString() == tp &&
            (id.isEmpty() || m.value(QStringLiteral("id")).toString() == id))
            return true;
    }
    return false;
}
void bind(QObject* root, const QString& oid, const QString& srcRef, const QString& tp)
{
    root->setProperty("selectedObjectId", oid);
    QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
        Q_ARG(QVariant, QVariant(srcRef)),
        Q_ARG(QVariant, QVariant(tp)),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral(""))));
}
void unbind(QObject* root, const QString& oid, const QString& tp)
{
    root->setProperty("selectedObjectId", oid);
    QMetaObject::invokeMethod(root, "unbindTagFromSelectedObject",
        Q_ARG(QVariant, QVariant(tp)));
}
bool saveActivePage(QObject* root)
{
    // 注意：QML 函数经元对象返回值为 QVariant，用 Q_RETURN_ARG(bool) 会因类型不匹配导致
    // invokeMethod 返回 false 且【方法体不执行】。改用 QVariant 接收再转 bool，确保真正调用。
    QVariant vret;
    bool invoked = QMetaObject::invokeMethod(root, "saveActivePage", Q_RETURN_ARG(QVariant, vret));
    bool ok = vret.toBool();
    return ok;
}
void saveAndReopen(QObject* root, const QString& tmpPath)
{
    root->setProperty("projectSourcePath", tmpPath);
    root->setProperty("currentProjectFilePath", tmpPath);
    saveActivePage(root);
    QTest::qWait(80);
    root->setProperty("selectedObjectId", QString());
    QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(tmpPath)));
    QTest::qWait(60);
    ensureCanvasLoaded(root);
}
}

int main(int argc, char** argv)
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    qInstallMessageHandler(diagMsgHandler);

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

    // 载入现存 canonical 工程（metric-pressure 既有 bm.pressure，targetProperty="value"）。
    check(QFile::exists(hyPath), "canonical .hy exists");
    QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(hyPath)));
    QTest::qWait(60);
    ensureCanvasLoaded(root);

    // 临时诊断：判定 canvasWidgets 真为空还是测试读错（C++ property vs QQmlExpression 对比）+ 加载状态机。
    {
        QObject* canvas = findCanvas(root);
        dumpState(root, canvas, "INITIAL");
        // 诊断3 运行时确认：已提交的 QML 函数确实存在于加载的二进制中。
        QVariant mergedProbe;
        const bool okMbs = QMetaObject::invokeMethod(root, "mergeBindingsForSave",
            Q_RETURN_ARG(QVariant, mergedProbe), Q_ARG(QVariant, QVariantMap()), Q_ARG(QVariant, QVariantMap()));
        std::printf("[DIAG RES] mergeBindingsForSave present=%d (QML in binary)\n", okMbs ? 1 : 0);
    }

    {
        QObject* canvas = findCanvas(root);
        const QVariantMap w = findWidget(canvas, QStringLiteral("metric-pressure"));
        check(!w.isEmpty(), "loaded metric-pressure widget");
        // #6 修正前置断言：canonical 中既有绑定的 targetProperty 是 "value"（id 为 bm.pressure）。
        const QVariantList bms = w.value(QStringLiteral("bindingModels")).toList();
        check(hasBinding(bms, QStringLiteral("value"), QString()), "pre-existing binding targetProperty=value retained after load");
        check(hasBindingId(bms, QStringLiteral("value"), QStringLiteral("bm.pressure")), "pre-existing binding id=bm.pressure retained after load");
    }

    // 1) 新增绑定：motor.status → alarmState（独立 tp，避免覆盖既有 value 绑定）
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("motor.status"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("motor.status")),
              "P15 add: in-memory binding present (alarmState<-motor.status)");
        check(root->property("projectDirty").toBool(), "P15 add marks projectDirty");
        check(hasBinding(bms, QStringLiteral("value"), QString()), "P15 add: pre-existing value binding intact in memory");
    }
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("motor.status")),
              "add->save->reopen: binding restored (alarmState<-motor.status)");
        check(hasBinding(bms, QStringLiteral("value"), QString()),
              "add->save->reopen: pre-existing value binding still present");
    }

    // 2) 修改 sourceRef：alarmState <- valve.position
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("valve.position"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("valve.position")),
              "modify->save->reopen: sourceRef updated (alarmState<-valve.position)");
        check(!hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("motor.status")),
              "modify: old sourceRef gone");
    }

    // 3) 解除绑定：unbind alarmState
    unbind(root, QStringLiteral("metric-pressure"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(!hasBinding(bms, QStringLiteral("alarmState"), QString()),
              "unbind->save->reopen: binding NOT resurrected (alarmState absent)");
        check(hasBinding(bms, QStringLiteral("value"), QString()),
              "unbind: other binding (value) intact");
    }

    // 4) 停留在 P15 时主工具栏保存也能持久化（跨页保存，#5）
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(120);
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("pump.temperature"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    check(root->property("projectDirty").toBool(), "P15 bind marks projectDirty while on P15");
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("pump.temperature")),
              "P15-stay save->reopen: binding from P15 persisted (alarmState<-pump.temperature)");
    }
    unbind(root, QStringLiteral("metric-pressure"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(!hasBinding(bms, QStringLiteral("alarmState"), QString()),
              "P15-stay unbind->reopen: still not resurrected");
    }

    // 5) 两个对象分别绑定同一 targetProperty（value），互不串台
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("tank.level"), QStringLiteral("value"));
    bind(root, QStringLiteral("metric-flow"), QStringLiteral("flow.rate"), QStringLiteral("value"));
    QTest::qWait(20);
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bmA = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        const QVariantList bmB = bindingsOf(canvas, QStringLiteral("metric-flow"));
        check(hasBinding(bmA, QStringLiteral("value"), QStringLiteral("tank.level")),
              "two-objects: metric-pressure value<-tank.level");
        check(hasBinding(bmB, QStringLiteral("value"), QStringLiteral("flow.rate")),
              "two-objects: metric-flow value<-flow.rate (no cross-talk)");
        check(!hasBinding(bmA, QStringLiteral("value"), QStringLiteral("flow.rate")),
              "two-objects negative: metric-pressure value not flow.rate");
        check(!hasBinding(bmB, QStringLiteral("value"), QStringLiteral("tank.level")),
              "two-objects negative: metric-flow value not tank.level");
    }

    // 6) 已有 BindingModel 稳定 id 保真（bm.pressure 跨保存不变）
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBindingId(bms, QStringLiteral("value"), QStringLiteral("bm.pressure")),
              "existing binding id preserved (bm.pressure) across save/reopen");
    }

    // 7) 写入失败保护：写入路径为目录时应失败，且不清除 dirty、不丢编辑
    {
        const QString wfailDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
            + QStringLiteral("/huayan_wfail");
        QDir().mkpath(wfailDir);
        bind(root, QStringLiteral("metric-pressure"), QStringLiteral("motor.vibration"), QStringLiteral("alarmState"));
        QTest::qWait(20);
        const bool dirtyBefore = root->property("projectDirty").toBool();
        root->setProperty("projectSourcePath", wfailDir);   // 目录 → 保存失败
        root->setProperty("currentProjectFilePath", wfailDir);
        const bool saveOk = saveActivePage(root);
        QTest::qWait(80);
        check(!saveOk, "write-failure: saveActivePage returns false on unwritable path");
        check(root->property("projectDirty").toBool(), "write-failure: projectDirty preserved (not cleared on failure)");
        check(dirtyBefore, "write-failure: dirty was set by edit before failed save");
        // 恢复有效路径后再次保存应成功，且编辑被保留
        root->setProperty("projectSourcePath", tmpPath);
        root->setProperty("currentProjectFilePath", tmpPath);
        const bool saveOk2 = saveActivePage(root);
        QTest::qWait(80);
        check(saveOk2, "write-failure: recover save to valid path succeeds");
        QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(tmpPath)));
        QTest::qWait(60);
        ensureCanvasLoaded(root);
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("motor.vibration")),
              "write-failure: edit preserved after recover save");
    }

    // 8) 连续保存幂等：再次保存同一编辑后重开仍保真
    {
        bind(root, QStringLiteral("metric-pressure"), QStringLiteral("motor.vibration"), QStringLiteral("alarmState"));
        QTest::qWait(20);
        saveAndReopen(root, tmpPath);   // 第一次保存+重开
        saveAndReopen(root, tmpPath);   // 连续第二次保存+重开
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("motor.vibration")),
              "consecutive-save: binding idempotent across repeated save/reopen");
    }

    std::printf(g_failures == 0 ? "BINDING-LIFECYCLE PASS\n" : "BINDING-LIFECYCLE FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
