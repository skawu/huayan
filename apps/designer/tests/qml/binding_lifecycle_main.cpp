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
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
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
    // #1177 P0-2：传入 4 个参数，第 4 个为 undefined（未修改 fallback），使 bindTagToSelectedObject
    // 保留既有数值 fallback，不写入空字符串覆盖。
    QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
        Q_ARG(QVariant, QVariant(srcRef)),
        Q_ARG(QVariant, QVariant(tp)),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant()));
}
void unbind(QObject* root, const QString& oid, const QString& tp)
{
    root->setProperty("selectedObjectId", oid);
    QMetaObject::invokeMethod(root, "unbindTagFromSelectedObject",
        Q_ARG(QVariant, QVariant(tp)));
}

// P0-2：从 P15 实际编辑路径（bindTagToSelectedObject）验证「仅改 sourceRef 保留数值 fallback」
// 三种情况（未修改/明确清空/设新值），并落盘往返确认。
// 说明：直接调用真实 QML 函数、读写真实 root.objectBindings 属性（非构造 QVariant 参数），
// 避免 QVariant→JS 复杂嵌套对象传参的 marshaling 不确定性。
void testP02FallbackFidelity(QObject* root)
{
    auto makeOb = [&]() -> QVariantMap {
        QVariantMap entry;
        entry[QStringLiteral("targetProperty")] = QStringLiteral("value");
        entry[QStringLiteral("sourceRef")] = QStringLiteral("motor.status");
        entry[QStringLiteral("fallbackValue")] = 12;   // 数值回退（JSON number）
        QVariantList list; list << entry;
        QVariantMap ob = root->property("objectBindings").toMap();
        ob[QStringLiteral("metric-pressure")] = list;
        return ob;
    };
    auto readFb = [&](QString* outSrc) -> QVariant {
        QVariantMap ob = root->property("objectBindings").toMap();
        QVariantList bms = ob[QStringLiteral("metric-pressure")].toList();
        for (const QVariant& b : bms) {
            QVariantMap m = b.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")) {
                if (outSrc) *outSrc = m.value(QStringLiteral("sourceRef")).toString();
                return m.value(QStringLiteral("fallbackValue"));
            }
        }
        return QVariant();
    };

    // 情况 A：仅改 sourceRef（fallback 传 undefined）→ 保留数值 12
    root->setProperty("objectBindings", makeOb());
    root->setProperty("selectedObjectId", QStringLiteral("metric-pressure"));
    QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
        Q_ARG(QVariant, QVariant(QStringLiteral("tank.level"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant()));   // undefined：未修改 fallback
    {
        QString src; QVariant fb = readFb(&src);
        const bool srcOk = (src == QStringLiteral("tank.level"));
        const bool fbOk = (fb.toDouble() == 12.0) && (fb.type() != QVariant::String);
        check(srcOk, "P0-2(A): sourceRef updated when only sourceRef edited");
        check(fbOk, "P0-2(A): numeric fallbackValue (12) preserved (not overwritten by empty string)");
    }

    // 情况 B：用户明确清空（fallback 传 ""）→ 写入空串
    root->setProperty("objectBindings", makeOb());
    root->setProperty("selectedObjectId", QStringLiteral("metric-pressure"));
    QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
        Q_ARG(QVariant, QVariant(QStringLiteral("tank.level"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral(""))));   // 明确清空
    {
        QString src; QVariant fb = readFb(&src);
        check(fb.toString() == QStringLiteral(""), "P0-2(B): explicit clear writes empty fallback");
    }

    // 情况 C：用户设置新值（fallback 传 "5"）→ 写入新值
    root->setProperty("objectBindings", makeOb());
    root->setProperty("selectedObjectId", QStringLiteral("metric-pressure"));
    QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
        Q_ARG(QVariant, QVariant(QStringLiteral("tank.level"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("5"))));   // 设新值
    {
        QString src; QVariant fb = readFb(&src);
        check(fb.toString() == QStringLiteral("5"), "P0-2(C): explicit new value (5) written");
    }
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

// P0-4：同一 targetProperty 下「类型默认 Binding」与「用户实例 Binding」的优先级。
// 通过真实 mergeBindingsForSave（JSON-IO 辅助，避免 C++↔QML 嵌套对象 marshaling 不确定性）验证：
//   基线含 [类型默认, 实例] 同 tp → 无用户编辑时实例胜出；有用户编辑时用户胜出。
void testP04InheritancePriority(QObject* root)
{
    // 基线：同 targetProperty("value") 下，先类型默认、后实例覆盖。
    const QString baseJson = QStringLiteral(
        "[{\"id\":\"def\",\"targetProperty\":\"value\",\"sourceRef\":\"default.tag\",\"fromAssetCatalog\":true},"
        "{\"id\":\"inst\",\"targetProperty\":\"value\",\"sourceRef\":\"instance.tag\",\"inherit\":true}]");

    // 情况 1：无用户编辑 → 实例（inst，last）应胜出。
    QVariant res1;
    QMetaObject::invokeMethod(root, "mergeBindingsForSaveFromJson",
        Q_RETURN_ARG(QVariant, res1),
        Q_ARG(QVariant, QVariant(baseJson)), Q_ARG(QVariant, QVariant(QStringLiteral("{}"))));
    const QJsonArray out1 = QJsonDocument::fromJson(res1.toString().toUtf8()).array();
    bool p4a = false;
    for (const QJsonValue& v : out1) {
        const QJsonObject m = v.toObject();
        if (m[QStringLiteral("targetProperty")].toString() == QStringLiteral("value")
                && m[QStringLiteral("sourceRef")].toString() == QStringLiteral("instance.tag")
                && m[QStringLiteral("id")].toString() == QStringLiteral("inst"))
            p4a = true;
    }
    check(p4a, "P0-4(A): 同 tp 下实例绑定优先于类型默认（无用户编辑时实例胜出）");

    // 情况 2：用户实例编辑 → 用户编辑覆盖实例。
    const QString obJson = QStringLiteral(
        "{\"obj-p4\":[{\"targetProperty\":\"value\",\"sourceRef\":\"user.edit.tag\"}]}");
    QVariant res2;
    QMetaObject::invokeMethod(root, "mergeBindingsForSaveFromJson",
        Q_RETURN_ARG(QVariant, res2),
        Q_ARG(QVariant, QVariant(baseJson)), Q_ARG(QVariant, QVariant(obJson)));
    const QJsonArray out2 = QJsonDocument::fromJson(res2.toString().toUtf8()).array();
    bool p4b = false;
    for (const QJsonValue& v : out2) {
        const QJsonObject m = v.toObject();
        if (m[QStringLiteral("targetProperty")].toString() == QStringLiteral("value")
                && m[QStringLiteral("sourceRef")].toString() == QStringLiteral("user.edit.tag"))
            p4b = true;
    }
    check(p4b, "P0-4(B): 同 tp 下用户实例编辑优先于类型默认/实例基线");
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

    // 载入现存 canonical 工程（metric-pressure 既有 bm.pressure，targetProperty="value"）。
    check(QFile::exists(hyPath), "canonical .hy exists");
    QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(hyPath)));
    QTest::qWait(60);
    ensureCanvasLoaded(root);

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

    // P0-2 内存态三情况（未修改/清空/设新值）验证
    testP02FallbackFidelity(root);

    // P0-4：同 tp 下类型默认 vs 用户实例 Binding 优先级
    testP04InheritancePriority(root);

    // P0-2 落盘往返：仅改 sourceRef 保留数值 fallback（真实保存→重开）
    {
        QVariantMap entry;
        entry[QStringLiteral("targetProperty")] = QStringLiteral("value");
        entry[QStringLiteral("sourceRef")] = QStringLiteral("motor.status");
        entry[QStringLiteral("fallbackValue")] = 12;   // 数值回退
        QVariantList list; list << entry;
        QVariantMap ob = root->property("objectBindings").toMap();
        ob[QStringLiteral("metric-pressure")] = list;
        root->setProperty("objectBindings", ob);
        // P15 仅改 sourceRef（不传 fallback → 保留）
        bind(root, QStringLiteral("metric-pressure"), QStringLiteral("tank.level"), QStringLiteral("value"));
        saveAndReopen(root, tmpPath);
        QObject* canvas = findCanvas(root);
        const QVariantList rbms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        bool rbSrc = false, rbFb = false;
        for (const QVariant& b : rbms) {
            QVariantMap m = b.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")) {
                rbSrc = (m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("tank.level"));
                QVariant fb = m.value(QStringLiteral("options")).toMap().value(QStringLiteral("fallbackValue"));
                if (!fb.isValid()) fb = m.value(QStringLiteral("fallbackValue"));
                rbFb = (fb.toDouble() == 12.0) && (fb.type() != QVariant::String);
            }
        }
        check(rbSrc, "P0-2(reopen): sourceRef persisted after save+reopen");
        check(rbFb, "P0-2(reopen): numeric fallbackValue (12) preserved after save+reopen");
    }

    // P0-1 / P0-3：工程身份保真（P15 commitProject 路径 + P11 画布路径）+ 内部字段不进入 canonical
    {
        // P0-1：工程身份保真（P15 commitProject 路径 + P11 画布路径）。
        // 不使用注入身份：验证修复后保存写出「当前已加载工程」的真实身份（修复前误用未定义的 root.projectId）。
        const QString curPid = root->property("currentProject").toMap().value(QStringLiteral("projectId")).toString();
        // P15 路径：commitProject 用 currentProject 身份写出
        QVariant vret;
        QMetaObject::invokeMethod(root, "commitProject",
            Q_RETURN_ARG(QVariant, vret), Q_ARG(QVariant, QVariant(tmpPath)));
        check(vret.toBool(), "P0-1: commitProject saved with currentProject identity");
        QTest::qWait(40);
        // P11 路径：主工具栏保存（当前停留在画布页）也写出正确身份
        saveActivePage(root);
        QTest::qWait(60);
        QFile f(tmpPath);
        check(f.open(QIODevice::ReadOnly), "P0-1/3: saved .hy readable");
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        check(!doc.isNull(), "P0-1/3: .hy parses as JSON");
        // 注意：ProjectDocumentController 将 document.project.projectId/name 落盘为 metadata.id/name，
        // 页面落盘为顶层 pages（非 document.project.pages）。
        const QJsonObject meta = doc.object().value(QStringLiteral("metadata")).toObject();
        const QString savedPid = meta.value(QStringLiteral("id")).toString();
        check(!savedPid.isEmpty(), "P0-1: saved .hy metadata.id non-empty (fix: not lost via root.projectId/Name)");
        check(savedPid == curPid, "P0-1: saved projectId matches current project identity");
        check(!meta.value(QStringLiteral("name")).toString().isEmpty(), "P0-1: saved project name non-empty (not lost)");
        bool hasInternal = false;
        const QJsonArray pages = doc.object().value(QStringLiteral("pages")).toArray();
        for (const QJsonValue& pg : pages) {
            const QJsonArray items = pg.toObject().value(QStringLiteral("items")).toArray();
            for (const QJsonValue& it : items) {
                const QJsonObject o = it.toObject();
                if (o.contains(QStringLiteral("loadedBoundTps"))
                        || o.contains(QStringLiteral("loadedBindingModels"))
                        || o.contains(QStringLiteral("_loadedBoundTps")))
                    hasInternal = true;
            }
        }
        check(!hasInternal, "P0-3: no internal helper fields (loadedBoundTps/loadedBindingModels/_loadedBoundTps) in canonical items");
    }

    std::printf(g_failures == 0 ? "BINDING-LIFECYCLE PASS\n" : "BINDING-LIFECYCLE FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
