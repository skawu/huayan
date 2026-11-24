// #1177 PR#3077 复审整改（回应云端 Owner 6783289423）：Inspector / bindings Binding 真实合成输入事件验证。
//
// 与 inspector_edit_main.cpp（METHOD-LEVEL：setProperty + emitSignal 模拟提交）互补——
// 本测试改用真实 Qt Quick 合成输入驱动真实 Inspector TextField / 绑定面板「添加绑定」按钮，
// 并对 bindings 绑定施以「真实 canonical Tag 选择 → 提交 → 保存 → 可解析重开」闭环验证。
//
// 关键纠正（相对 124e6463 初版）：
//  * 初版用硬编码伪 Tag `S1.Sim.压力读数` 冒充成功绑定（canonical 工程仅 pressure/flow_rate/motor_status），
//    且仅 substring 匹配，属假阳性。本版移除伪 Tag，改从实时 projectTags 选取真实存在的 Tag（pressure），
//    并对 sourceRef 做精确相等 + ∈ canonical projectTags 断言；另设负例证明伪 Tag 会被判定为非可解析绑定（旧测试为红）。
//  * 经核查：HyBindingsActionsPanel.bindingTagCombo.model = projectTags（唯一事实源），真实用户经 ComboBox
//    只能选 canonical Tag，产品在该可达用户路径已是 fail-closed；初版伪 Tag 属测试绕过 UI，非产品缺陷，按纪律只修正测试。
//
// 合成输入机制（对齐源码，非 QTest::keyClicks）：
//  * 键盘：forceActiveFocus + 逐字符 postEvent(QKeyEvent) 到窗口（证据_main.cpp 同底层机制）；
//    本 Qt 构建未暴露 QWindow 版 QTest::keyClicks 声明，故走官方底层输入分发。
//  * 鼠标：QTest::mouseClick(QWindow*, QPoint) 命中真实「添加绑定」按钮（project_session 同机制）。
//
// 证据等级（严格区分，不互相替代）：
//  * [METHOD]           方法级：setProperty + 调用真实 QML 用户动作处理函数（binding*ChangedByUser）；
//                        绑定属性/Tag 选择经 ComboBox.onActivated 同一 handler（值取自实时 projectTags，非硬编码伪 Tag）。
//  * [SYNTHETIC-INPUT]  合成输入级：forceActiveFocus + postEvent(QKeyEvent) 键盘、QTest::mouseClick 鼠标。
//  * [IN-PROCESS-REBUILD] 进程内重建级：销毁首个引擎/控制器后全新实例化，重开同一 .hy（真实 Designer QML/Controller 重开，非独立进程）。
//  * [INDEPENDENT-PROCESS-DESIGNER-RELOAD] 独立进程 Designer 重开级：QProcess 派生全新 OS 进程，完整加载
//                        QQmlApplicationEngine + ProjectDocumentController 重开 .hy，核验绑定 sourceRef 精确可解析（高于 disk-JSON）。
//  * [INDEPENDENT-PROCESS-DISK-JSON] 独立进程磁盘 JSON 级：QProcess 派生进程仅用 QFile+QJsonDocument 解析 .hy
//                        （不加载 QML/Controller，低于 DESIGNER-RELOAD），仅做文件级交叉核对。
//  * [REAL-GUI]         真实可见 Windows GUI：NOT VERIFIED（本机 offscreen，不抢占 Human 桌面）。
//  * [MANUAL]           人工体验：NOT VERIFIED。
//
// 仍属未覆盖（诚实标注，见复查点 4）：library 双击/拖放、绑定 Tag ComboBox 弹窗的真实鼠标点击选择（popup 合成点击）尚未被本项覆盖，
// 故 Tag 选择标注为 [METHOD]（ComboBox 模型驱动 + 真实 handler），不泛化为完整用户事件链。
//
// 若本机 offscreen 无法把合成输入分发到 QML 控件，相关断言如实标记 SYNTHETIC-INPUT NOT VERIFIED，不伪造事件、不扩展框架凑测试。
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
#include <QKeyEvent>
#include <QStandardPaths>
#include <QFile>
#include <QProcess>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QString>
#include <cstdio>
#include <cstdlib>
#include <process.h>   // _exit（offscreen 下跳过静态析构，避免 QGuiApplication 析构挂起）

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
QVariantMap findWidget(QObject* canvas, const QString& id)
{
    const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
    for (const QVariant& w : ws)
        if (w.toMap().value(QStringLiteral("id")).toString() == id) return w.toMap();
    return QVariantMap();
}
int widgetIndex(QObject* canvas, const QString& id)
{
    const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
    for (int i = 0; i < ws.size(); ++i)
        if (ws.at(i).toMap().value(QStringLiteral("id")).toString() == id) return i;
    return -1;
}

// 合成键盘输入：逐字符 post 真实 QKeyEvent 到窗口（焦点项接收），等价于 QTest::keyClicks(QWindow*)。
void typeText(QWindow* win, const QString& text)
{
    for (const QChar& c : text) {
        QCoreApplication::postEvent(win, new QKeyEvent(QEvent::KeyPress, Qt::Key_unknown,
                                                      Qt::NoModifier, QString(c)));
        QCoreApplication::postEvent(win, new QKeyEvent(QEvent::KeyRelease, Qt::Key_unknown,
                                                      Qt::NoModifier, QString(c)));
        QCoreApplication::processEvents();
    }
}

// 真实 Designer 重开快照：加载完整 QQmlApplicationEngine + ProjectDocumentController 打开工程，
// 读取指定 widget 的 label / value / bindingModels / projectTags。用于 [IN-PROCESS-REBUILD] 与
// [INDEPENDENT-PROCESS-DESIGNER-RELOAD] 两种证据等级（均为真实 QML/Controller 重开，非仅解析文件）。
struct WidgetSnapshot {
    QString label;
    double value = 0.0;
    QVariantList bindings;   // bindingModels（base + 用户投影合并后的画布态）
    QVariantList projectTags;
};
bool loadDesignerAndReadWidget(const QString& path, const QString& id, WidgetSnapshot& out)
{
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) return false;
    QObject* root = engine.rootObjects().constFirst();
    if (!invoke1(root, "openProjectAt", QVariant(path))) return false;
    invoke1(root, "activatePage", QVariant(QStringLiteral("canvas")));
    QTest::qWait(700);
    QObject* canvas = findCanvas(root);
    if (!canvas) return false;
    const QVariantMap w = findWidget(canvas, id);
    if (w.isEmpty()) return false;
    out.label = w.value(QStringLiteral("label")).toString();
    out.value = w.value(QStringLiteral("componentProperties")).toMap().value(QStringLiteral("value")).toDouble();
    out.bindings = w.value(QStringLiteral("bindingModels")).toList();
    // projectTags 来自绑定面板（canonical 工程点位投影）。
    QObject* panel = root->findChild<QObject*>(QStringLiteral("bindingActionsPanel"));
    if (panel) out.projectTags = panel->property("projectTags").value<QVariantList>();
    return true;
}

// ── 独立 OS 进程：仅用 QFile+QJsonDocument 解析 .hy（[INDEPENDENT-PROCESS-DISK-JSON]，低于 Designer 重开）──
int verifyReopenedDiskJson(const QString& path)
{
    int failures = 0;
    auto vcheck = [&failures](bool ok, const QString& msg) {
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", msg.toUtf8().constData());
        if (!ok) ++failures;
    };
    QFile f(path);
    const bool readable = f.open(QIODevice::ReadOnly | QIODevice::Text);
    vcheck(readable, QStringLiteral("[INDEPENDENT-PROCESS-DISK-JSON] cross-process: .hy readable"));
    if (!readable) return 1;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    const QJsonObject content = doc.object().value(QStringLiteral("content")).toObject();
    const QJsonObject data = content.value(QStringLiteral("data")).toObject();
    const QJsonArray tags = data.value(QStringLiteral("tags")).toArray();
    QStringList canonicalTags;
    for (const QJsonValue& tv : tags) canonicalTags.append(tv.toObject().value(QStringLiteral("name")).toString());
    const QJsonObject pres = content.value(QStringLiteral("presentation")).toObject();
    const QJsonArray pages = pres.value(QStringLiteral("pages")).toArray();
    if (pages.isEmpty()) { vcheck(false, QStringLiteral("[INDEPENDENT-PROCESS-DISK-JSON] pages present")); return 1; }
    const QJsonObject page0 = pages.at(0).toObject();
    QJsonObject mp;
    for (const QJsonValue& iv : page0.value(QStringLiteral("items")).toArray())
        if (iv.toObject().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure"))
            mp = iv.toObject();
    vcheck(!mp.isEmpty(), QStringLiteral("[INDEPENDENT-PROCESS-DISK-JSON] stable objectId metric-pressure preserved"));
    if (!mp.isEmpty()) {
        const QString label = mp.value(QStringLiteral("label")).toString();
        vcheck(label == QStringLiteral("出口压力(合成输入改)"),
               QStringLiteral("[INDEPENDENT-PROCESS-DISK-JSON] synthetic keyboard label persisted: %1").arg(label));
        const double val = mp.value(QStringLiteral("properties")).toObject()
                              .value(QStringLiteral("value")).toDouble();
        vcheck(val > 4.199 && val < 4.201,
               QStringLiteral("[INDEPENDENT-PROCESS-DISK-JSON] synthetic keyboard value persisted: %1").arg(val));
        // 精确匹配真实 canonical Tag 绑定（targetProperty 区分既有 bm.pressure）。
        bool bindOk = false;
        bool canonicalOk = false;
        for (const QJsonValue& bv : mp.value(QStringLiteral("bindingModels")).toArray()) {
            const QJsonObject b = bv.toObject();
            if (b.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("flow")) {
                const QString srcRef = b.value(QStringLiteral("sourceRef")).toString();
                bindOk = true;
                canonicalOk = canonicalTags.contains(srcRef);
                vcheck(srcRef == QStringLiteral("pressure"),
                       QStringLiteral("[INDEPENDENT-PROCESS-DISK-JSON] binding targetProperty=flow has exact sourceRef=pressure: %1").arg(srcRef));
            }
        }
        vcheck(bindOk, QStringLiteral("[INDEPENDENT-PROCESS-DISK-JSON] synthetic binding (targetProperty=flow) persisted"));
        vcheck(canonicalOk, QStringLiteral("[INDEPENDENT-PROCESS-DISK-JSON] persisted sourceRef is a canonical project tag"));
    }
    std::printf(failures == 0 ? "INDEPENDENT-PROCESS-DISK-JSON VERIFY PASS\n" : "INDEPENDENT-PROCESS-DISK-JSON VERIFY FAIL (%d)\n", failures);
    return failures == 0 ? 0 : 1;
}

// ── 独立 OS 进程：完整 Designer QML/Controller 重开（[INDEPENDENT-PROCESS-DESIGNER-RELOAD]，高于 disk-JSON）──
int reopenDesignerAndVerify(const QString& path)
{
    int failures = 0;
    auto vcheck = [&failures](bool ok, const QString& msg) {
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", msg.toUtf8().constData());
        if (!ok) ++failures;
    };
    WidgetSnapshot snap;
    const bool loaded = loadDesignerAndReadWidget(path, QStringLiteral("metric-pressure"), snap);
    vcheck(loaded, QStringLiteral("[INDEPENDENT-PROCESS-DESIGNER-RELOAD] fresh engine+controller reopened project"));
    if (loaded) {
        vcheck(snap.label == QStringLiteral("出口压力(合成输入改)"),
               QStringLiteral("[INDEPENDENT-PROCESS-DESIGNER-RELOAD] synthetic keyboard label persisted: %1").arg(snap.label));
        vcheck(snap.value > 4.199 && snap.value < 4.201,
               QStringLiteral("[INDEPENDENT-PROCESS-DESIGNER-RELOAD] synthetic keyboard value persisted: %1").arg(snap.value));
        bool bindOk = false;
        bool canonicalOk = false;
        QString srcRef;
        for (const QVariant& b : snap.bindings) {
            if (b.toMap().value(QStringLiteral("targetProperty")).toString() == QStringLiteral("flow")) {
                srcRef = b.toMap().value(QStringLiteral("sourceRef")).toString();
                bindOk = true;
                canonicalOk = snap.projectTags.contains(srcRef);
            }
        }
        vcheck(bindOk, QStringLiteral("[INDEPENDENT-PROCESS-DESIGNER-RELOAD] synthetic binding (targetProperty=flow) reloaded"));
        vcheck(srcRef == QStringLiteral("pressure"),
               QStringLiteral("[INDEPENDENT-PROCESS-DESIGNER-RELOAD] reloaded binding exact sourceRef=pressure: %1").arg(srcRef));
        vcheck(canonicalOk, QStringLiteral("[INDEPENDENT-PROCESS-DESIGNER-RELOAD] reloaded sourceRef is canonical (resolvable)"));
    }
    std::printf(failures == 0 ? "INDEPENDENT-PROCESS-DESIGNER-RELOAD VERIFY PASS\n" : "INDEPENDENT-PROCESS-DESIGNER-RELOAD VERIFY FAIL (%d)\n", failures);
    return failures == 0 ? 0 : 1;
}

// 在已加载的 shell（root）上，经真实 handler 选中绑定属性/Tag（值取自实时 projectTags），并合成点击「添加绑定」。
// 返回新增绑定对应的 targetProperty（用于后续断言）。bindProp=目标构件属性名；bindTag=真实 canonical Tag。
QString submitBindingViaRealHandlers(QObject* root, QObject* panel, QWindow* window,
                                     const QString& bindProp, const QString& bindTag, const QString& sourcePath)
{
    panel->setProperty("bindingProperty", QVariant(bindProp));
    QMetaObject::invokeMethod(panel, "bindingPropertyChangedByUser", Q_ARG(QString, bindProp));
    // [METHOD] 绑定 Tag 选择：值与 ComboBox.onActivated 同一 handler（bindingTagChangedByUser），
    // 且 bindTag 取自实时 projectTags（canonical），非硬编码伪 Tag。
    panel->setProperty("bindingTag", QVariant(bindTag));
    QMetaObject::invokeMethod(panel, "bindingTagChangedByUser", Q_ARG(QString, bindTag));
    // [SYNTHETIC-INPUT] 真实键入 sourcePath 到 TextField。
    QObject* srcField = panel->findChild<QObject*>(QStringLiteral("bindingSourcePathField"));
    if (srcField) {
        QQuickItem* si = qobject_cast<QQuickItem*>(srcField);
        si->forceActiveFocus();
        QTest::qWait(60);
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Delete);
        QTest::qWait(20);
        typeText(window, sourcePath);
        QTest::qWait(20);
        QTest::keyClick(window, Qt::Key_Return);
        QTest::qWait(40);
    }
    // [SYNTHETIC-INPUT] 真实鼠标点击「添加绑定」按钮。
    QObject* applyBtn = panel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
    if (applyBtn) {
        QQuickItem* ab = qobject_cast<QQuickItem*>(applyBtn);
        const QPointF center = ab->mapToItem(ab->window()->contentItem(),
                                            QPointF(ab->width() / 2.0, ab->height() / 2.0));
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, center.toPoint());
        QTest::qWait(80);
    }
    return bindProp; // targetProperty = bindProp（bindTagToSelectedObject 以 prop 作为 targetProperty）
}

} // namespace

int main(int argc, char** argv)
{
    if (argc >= 3 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--verify-reopen-disk")) {
        QCoreApplication core(argc, argv);
        const int r = verifyReopenedDiskJson(QString::fromLocal8Bit(argv[2]));
        fflush(stdout); fflush(stderr); _exit(r);
    }
    if (argc >= 3 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--reopen-designer")) {
        QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
        qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
        qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
        QGuiApplication app(argc, argv);   // 需 GUI app 才能加载 QML 引擎
        const int r = reopenDesignerAndVerify(QString::fromLocal8Bit(argv[2]));
        fflush(stdout); fflush(stderr); _exit(r);
    }
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("INSPECTOR-SYNTHETIC-INPUT start\n"); fflush(stdout);
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    std::printf("INSPECTOR-SYNTHETIC-INPUT app constructed\n"); fflush(stdout);

    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    const QString userCopy = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-synthetic-input-usercopy.hy");
    QFile::remove(userCopy);
    check(QFile::copy(src, userCopy), QStringLiteral("create user copy: %1").arg(userCopy));

    QObject* root = nullptr;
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
        QQuickWindow* window = qobject_cast<QQuickWindow*>(root);
        check(window != nullptr, QStringLiteral("QQuickWindow available for synthetic input"));
        window->setWidth(1920);
        window->setHeight(1080);
        window->show();
        window->requestActivate();

        check(QFile::exists(userCopy), QStringLiteral("user copy exists"));
        check(invoke1(root, "openProjectAt", QVariant(userCopy)), QStringLiteral("[METHOD] openProjectAt(userCopy)"));
        invoke1(root, "activatePage", QVariant(QStringLiteral("canvas")));
        QTest::qWait(700);
        QObject* canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("canvas canvas instantiated"));

        // 真实选中 metric-pressure（等同鼠标点选：设置 selectedWidgetIndex + applyWidgetSelection）。
        const int idx = widgetIndex(canvas, QStringLiteral("metric-pressure"));
        check(idx >= 0, QStringLiteral("metric-pressure found in canvas"));
        canvas->setProperty("selectedWidgetIndex", QVariant(idx));
        QMetaObject::invokeMethod(canvas, "applyWidgetSelection");
        QTest::qWait(80);
        const QVariant aiw = root->property("activeInspectorWidget");
        check(aiw.isValid() && !aiw.isNull(),
              QStringLiteral("[METHOD] real selection wires inspector (activeInspectorWidget set)"));

        // ── 合成输入：Inspector 标题 TextField（真实键盘链）──
        QObject* label = root->findChild<QObject*>(QStringLiteral("inspLabel"));
        check(label != nullptr, QStringLiteral("real inspector label TextField exists"));
        {
            QQuickItem* li = qobject_cast<QQuickItem*>(label);
            li->forceActiveFocus();
            QTest::qWait(60);
            const bool focused = li->hasActiveFocus();
            check(focused, QStringLiteral("[SYNTHETIC-INPUT] label TextField received active focus"));
            QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);   // 全选
            QTest::keyClick(window, Qt::Key_Delete);                  // 清空
            QTest::qWait(20);
            typeText(window, QStringLiteral("出口压力(合成输入改)"));  // 真实键入
            QTest::qWait(20);
            QTest::keyClick(window, Qt::Key_Return);                  // 真实回车提交
            QTest::qWait(80);
            const QString newLabel = findWidget(canvas, QStringLiteral("metric-pressure"))
                                        .value(QStringLiteral("label")).toString();
            check(newLabel == QStringLiteral("出口压力(合成输入改)"),
                  QStringLiteral("[SYNTHETIC-INPUT] keyboard typing into label TextField updated widget: %1")
                      .arg(newLabel));
        }

        // ── 合成输入：schema 驱动组件属性 value TextField（真实键盘链）──
        QObject* propRepeater = root->findChild<QObject*>(QStringLiteral("inspectorPropRepeater"));
        check(propRepeater != nullptr, QStringLiteral("component-property Repeater exists"));
        auto delegateAt = [propRepeater](int i) -> QQuickItem* {
            QQuickItem* d = nullptr;
            if (propRepeater)
                QMetaObject::invokeMethod(propRepeater, "itemAt",
                                          Q_RETURN_ARG(QQuickItem*, d), Q_ARG(int, i));
            return d;
        };
        auto fieldByName = [&delegateAt, propRepeater](const QString& name) -> QObject* {
            if (!propRepeater) return nullptr;
            const int n = propRepeater->property("count").toInt();
            for (int i = 0; i < n; ++i) {
                QQuickItem* d = delegateAt(i);
                if (d) if (QObject* f = d->findChild<QObject*>(name)) return f;
            }
            return nullptr;
        };
        QObject* valueField = fieldByName(QStringLiteral("inspProp_value"));
        check(valueField != nullptr, QStringLiteral("catalog-driven 实时值 editor exists in inspector"));
        if (valueField) {
            QQuickItem* vi = qobject_cast<QQuickItem*>(valueField);
            vi->forceActiveFocus();
            QTest::qWait(60);
            check(vi->hasActiveFocus(), QStringLiteral("[SYNTHETIC-INPUT] value TextField received active focus"));
            QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
            QTest::keyClick(window, Qt::Key_Delete);
            QTest::qWait(20);
            typeText(window, QStringLiteral("4.2"));
            QTest::qWait(20);
            QTest::keyClick(window, Qt::Key_Return);
            QTest::qWait(80);
            const double v = findWidget(canvas, QStringLiteral("metric-pressure"))
                                .value(QStringLiteral("componentProperties")).toMap()
                                .value(QStringLiteral("value")).toDouble();
            check(v > 4.199 && v < 4.201,
                  QStringLiteral("[SYNTHETIC-INPUT] keyboard typing into value field updated componentProperties: %1").arg(v));
        }

        // ── 负例：错误输入（非数字）不得写入工程权威，且就地显示字段级错误 ──
        if (valueField) {
            QQuickItem* vi = qobject_cast<QQuickItem*>(valueField);
            vi->forceActiveFocus();
            QTest::qWait(60);
            QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
            QTest::keyClick(window, Qt::Key_Delete);
            QTest::qWait(20);
            typeText(window, QStringLiteral("abc"));   // 非法 double
            QTest::qWait(20);
            QTest::keyClick(window, Qt::Key_Return);
            QTest::qWait(80);
            const double vBad = findWidget(canvas, QStringLiteral("metric-pressure"))
                                   .value(QStringLiteral("componentProperties")).toMap()
                                   .value(QStringLiteral("value")).toDouble();
            check(vBad > 4.199 && vBad < 4.201,
                  QStringLiteral("[SYNTHETIC-INPUT] invalid input 'abc' rejected (value stays 4.2): %1").arg(vBad));
            bool errorShown = false;
            const int n = propRepeater->property("count").toInt();
            for (int i = 0; i < n; ++i) {
                QQuickItem* d = delegateAt(i);
                if (d && !d->property("fieldError").toString().isEmpty()) errorShown = true;
            }
            check(errorShown, QStringLiteral("[SYNTHETIC-INPUT] invalid input surfaces visible field-level error"));
            check(valueField->property("text").toString() == QStringLiteral("4.2"),
                  QStringLiteral("[SYNTHETIC-INPUT] invalid input restores last valid value in field: %1")
                      .arg(valueField->property("text").toString()));
        }

        // ── bindings Binding：真实 canonical Tag 选择 → 合成提交 → 保存 → 可解析重开 ──
        QObject* panel = root->findChild<QObject*>(QStringLiteral("bindingActionsPanel"));
        check(panel != nullptr, QStringLiteral("real binding panel present in inspector"));
        root->setProperty("activeInspectorTab", QVariant(QStringLiteral("binding")));
        QTest::qWait(60);
        const QVariantList bpo = panel->property("bindingPropertyOptions").value<QVariantList>();
        check(bpo.size() > 0, QStringLiteral("binding panel exposes bindable properties: %1").arg(bpo.size()));
        const QVariantList projectTags = panel->property("projectTags").value<QVariantList>();
        // canonical 工程点位仅 pressure/flow_rate/motor_status；初版伪 Tag 必须不在其中。
        bool fakeIsCanonical = false;
        for (const QVariant& t : projectTags)
            if (t.toString() == QStringLiteral("S1.Sim.压力读数")) fakeIsCanonical = true;
        check(!fakeIsCanonical, QStringLiteral("[NEGATIVE] fake tag 'S1.Sim.压力读数' is NOT a canonical project tag (old distortion source)"));
        check(projectTags.contains(QStringLiteral("pressure")),
              QStringLiteral("[POSITIVE] canonical tag 'pressure' available for real selection"));

        // 捕获操作前选中对象的既有绑定（基线），用于后续精确比对。
        const QString selId = root->property("selectedObjectId").toString();
        const QVariantList bindsBefore = root->property("objectBindings").toMap().value(selId).value<QVariantList>();
        const int bindCountBefore = bindsBefore.size();

        // ── 负例：经初版同样的绕过（伪 Tag + 真实 handler）建立绑定，证明其 sourceRef 非 canonical，旧测试 substring 为假阳性 ──
        submitBindingViaRealHandlers(root, panel, window,
                                    QStringLiteral("status"), QStringLiteral("S1.Sim.压力读数"), QStringLiteral("data.value"));
        {
            const QVariantList bindsNow = root->property("objectBindings").toMap().value(selId).value<QVariantList>();
            bool fakeBindFound = false;
            bool fakeBindCanonical = false;
            for (const QVariant& b : bindsNow)
                if (b.toMap().value(QStringLiteral("targetProperty")).toString() == QStringLiteral("status")) {
                    fakeBindFound = true;
                    fakeBindCanonical = projectTags.contains(b.toMap().value(QStringLiteral("sourceRef")).toString());
                }
            // 旧测试以 sourceRef.contains("压力读数") 判成功 → 此处会误 PASS；新断言要求 ∈ canonical，伪 Tag 必 FAIL（即旧测试为红）。
            check(fakeBindFound, QStringLiteral("[NEGATIVE] bypass path created a dangling binding (old test's fake sourceRef)"));
            check(!fakeBindCanonical, QStringLiteral("[NEGATIVE] dangling sourceRef NOT canonical -> old substring check was false-positive (RED)"));
            // 清理：解除该伪绑定，保持工程干净（产品经 ComboBox 模型已是 fail-closed，真实用户路径无法选伪 Tag）。
            const bool removed = QMetaObject::invokeMethod(root, "unbindTagFromSelectedObject",
                                                         Q_ARG(QVariant, QVariant(QStringLiteral("status"))));
            check(removed, QStringLiteral("[NEGATIVE] dangling binding removed (unbindTagFromSelectedObject)"));
        }

        // ── 正例：真实 canonical Tag（取自 projectTags）合成选择 + 合成提交 ──
        // 选取 projectTags 中真实存在的 Tag（优先 pressure），绑定到真实可绑定属性 flow（与既有 bm.pressure targetProperty=value 区分）。
        QString realTag;
        for (const QVariant& t : projectTags)
            if (t.toString() == QStringLiteral("pressure")) realTag = QStringLiteral("pressure");
        if (realTag.isEmpty() && !projectTags.isEmpty()) realTag = projectTags.first().toString();
        check(!realTag.isEmpty(), QStringLiteral("[POSITIVE] resolved a real canonical tag to bind: %1").arg(realTag));
        // 绑定属性取 bpo 中的 "flow"（确保与既有 targetProperty=value 不冲突）。
        QString bindProp = QStringLiteral("flow");
        if (!bpo.contains(bindProp)) bindProp = bpo.first().toString();
        submitBindingViaRealHandlers(root, panel, window, bindProp, realTag, QStringLiteral("data.value"));
        {
            const QVariantList bindsNow = root->property("objectBindings").toMap().value(selId).value<QVariantList>();
            bool realBindOk = false;
            bool exactSrc = false;
            bool canonicalSrc = false;
            QString gotSrc;
            for (const QVariant& b : bindsNow)
                if (b.toMap().value(QStringLiteral("targetProperty")).toString() == bindProp) {
                    gotSrc = b.toMap().value(QStringLiteral("sourceRef")).toString();
                    realBindOk = true;
                    exactSrc = (gotSrc == realTag);
                    canonicalSrc = projectTags.contains(gotSrc);
                }
            check(realBindOk, QStringLiteral("[SYNTHETIC-INPUT+METHOD] real mouse click on 添加绑定 added canonical-tag binding to targetProperty=%1").arg(bindProp));
            check(exactSrc, QStringLiteral("[SYNTHETIC-INPUT+METHOD] binding sourceRef EXACTLY equals canonical tag '%1' (got '%2')").arg(realTag).arg(gotSrc));
            check(canonicalSrc, QStringLiteral("[SYNTHETIC-INPUT+METHOD] binding sourceRef is a canonical project tag (resolvable)"));
            // 计数受控：仅新增 1 条（基线 + 负例已清理）。
            check(bindsNow.size() == bindCountBefore + 1,
                  QStringLiteral("[SYNTHETIC-INPUT+METHOD] binding count controlled: before=%1 now=%2").arg(bindCountBefore).arg(bindsNow.size()));
        }

        // ── 保存用户副本（受控补丁 + 权威落盘）──
        root->setProperty("currentProjectFilePath", QVariant(userCopy));
        QMetaObject::invokeMethod(canvas, "saveCanvasLayout");
        QTest::qWait(120);
    } // 销毁首个引擎/控制器

    // ── 进程内引擎/控制器销毁重建 + 磁盘恢复：真实 Designer QML/Controller 重开（[IN-PROCESS-REBUILD]）──
    {
        WidgetSnapshot snap;
        const bool loaded = loadDesignerAndReadWidget(userCopy, QStringLiteral("metric-pressure"), snap);
        check(loaded, QStringLiteral("[IN-PROCESS-REBUILD] reopen user copy (engine/controller rebuild)"));
        check(snap.label == QStringLiteral("出口压力(合成输入改)"),
              QStringLiteral("[IN-PROCESS-REBUILD] preserves synthetic keyboard label: %1").arg(snap.label));
        check(snap.value > 4.199 && snap.value < 4.201,
              QStringLiteral("[IN-PROCESS-REBUILD] preserves synthetic keyboard value: %1").arg(snap.value));
        bool reopenBind = false;
        bool exactSrc = false;
        bool canonicalSrc = false;
        QString gotSrc;
        for (const QVariant& b : snap.bindings)
            if (b.toMap().value(QStringLiteral("targetProperty")).toString() == QStringLiteral("flow")) {
                gotSrc = b.toMap().value(QStringLiteral("sourceRef")).toString();
                reopenBind = true;
                exactSrc = (gotSrc == QStringLiteral("pressure"));
                canonicalSrc = snap.projectTags.contains(gotSrc);
            }
        check(reopenBind, QStringLiteral("[IN-PROCESS-REBUILD] preserves synthetic binding (targetProperty=flow)"));
        check(exactSrc, QStringLiteral("[IN-PROCESS-REBUILD] reopened binding exact sourceRef=pressure: %1").arg(gotSrc));
        check(canonicalSrc, QStringLiteral("[IN-PROCESS-REBUILD] reopened sourceRef canonical (resolvable)"));
    }

    // ── 独立进程磁盘 JSON 校验（[INDEPENDENT-PROCESS-DISK-JSON]，低于 Designer 重开）──
    {
        QProcess child;
        child.setProgram(QCoreApplication::applicationFilePath());
        child.setArguments({QStringLiteral("--verify-reopen-disk"), userCopy});
        child.start();
        const bool finished = child.waitForFinished(30000);
        const QByteArray childOut = child.readAllStandardOutput();
        const QByteArray childErr = child.readAllStandardError();
        std::printf("%s", childOut.constData());
        if (!childErr.isEmpty()) std::fprintf(stderr, "%s", childErr.constData());
        check(finished && child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0,
              QStringLiteral("[INDEPENDENT-PROCESS-DISK-JSON] independent process parsed saved .hy: finished=%1 exit=%2")
                  .arg(finished).arg(child.exitCode()));
    }

    // ── 独立进程 Designer QML/Controller 重开（[INDEPENDENT-PROCESS-DESIGNER-RELOAD]，高于 disk-JSON）──
    {
        QProcess child;
        child.setProgram(QCoreApplication::applicationFilePath());
        child.setArguments({QStringLiteral("--reopen-designer"), userCopy});
        child.start();
        const bool finished = child.waitForFinished(30000);
        const QByteArray childOut = child.readAllStandardOutput();
        const QByteArray childErr = child.readAllStandardError();
        std::printf("%s", childOut.constData());
        if (!childErr.isEmpty()) std::fprintf(stderr, "%s", childErr.constData());
        check(finished && child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0,
              QStringLiteral("[INDEPENDENT-PROCESS-DESIGNER-RELOAD] independent process reopened .hy via full QML/Controller: finished=%1 exit=%2")
                  .arg(finished).arg(child.exitCode()));
    }

    std::printf(g_failures == 0 ? "INSPECTOR-SYNTHETIC-INPUT PASS\n" : "INSPECTOR-SYNTHETIC-INPUT FAIL (%d)\n", g_failures);
    fflush(stdout); fflush(stderr);
    // offscreen 下 QGuiApplication 静态析构可能挂起；结果已打印，_exit 跳过析构强制退出（不冒充产品退出问题）。
    _exit(g_failures == 0 ? 0 : 1);
}
