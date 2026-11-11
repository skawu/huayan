// #1177 PR#3077 复审整改：Inspector / P15 Binding 真实合成输入事件验证（SYNTHETIC-INPUT 等级）。
//
// 与 inspector_edit_main.cpp（METHOD-LEVEL：setProperty + emitSignal 模拟提交）互补——
// 本测试改用真实 Qt Quick 合成输入：forceActiveFocus + QTest::keyClicks / keyClick（键盘链）
// 与 QTest::mouseClick（鼠标链）驱动真实 Inspector TextField / 绑定面板「添加绑定」按钮，
// 覆盖 焦点 → 键入 → 提交 → 状态变更 → 保存 → 独立进程重读。
//
// 证据等级（严格区分，不互相替代）：
//  * [METHOD]        方法级：setProperty + 调用真实 QML 用户动作处理函数（如 binding*ChangedByUser）。
//  * [SYNTHETIC-INPUT] 合成输入级：forceActiveFocus + QTest::keyClicks/keyClick（键盘）、QTest::mouseClick（鼠标）。
//  * [INDEPENDENT-PROCESS] 独立进程级：QProcess 派生全新 OS 进程读盘核对（跨进程保存契约）。
//  * [REAL-GUI]      真实可见 Windows GUI：NOT VERIFIED（本机 offscreen，不抢占 Human 桌面）。
//  * [MANUAL]        人工体验：NOT VERIFIED。
//
// 若本机 offscreen 无法把合成输入分发到 QML 控件，相关断言如实标记 SYNTHETIC-INPUT NOT VERIFIED，
// 不伪造事件、不扩展框架凑测试。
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

    // 合成键盘输入：逐字符 post 真实 QKeyEvent 到窗口（焦点项接收），等价于 QTest::keyClicks(QWindow*)，
    // 但本 Qt 构建未暴露 QWindow 版 keyClicks 声明，故走官方底层输入分发（evidence_main.cpp 同机制）。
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


// ── 独立 OS 进程模式（--verify-reopen <path>）──
int verifyReopened(const QString& path)
{
    int failures = 0;
    auto vcheck = [&failures](bool ok, const QString& msg) {
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", msg.toUtf8().constData());
        if (!ok) ++failures;
    };
    QFile f(path);
    const bool readable = f.open(QIODevice::ReadOnly | QIODevice::Text);
    vcheck(readable, QStringLiteral("[INDEPENDENT-PROCESS] cross-process: .hy readable"));
    if (!readable) return 1;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    const QJsonObject content = doc.object().value(QStringLiteral("content")).toObject();
    const QJsonObject pres = content.value(QStringLiteral("presentation")).toObject();
    const QJsonArray pages = pres.value(QStringLiteral("pages")).toArray();
    if (pages.isEmpty()) { vcheck(false, QStringLiteral("[INDEPENDENT-PROCESS] pages present")); return 1; }
    const QJsonObject page0 = pages.at(0).toObject();
    QJsonObject mp;
    for (const QJsonValue& iv : page0.value(QStringLiteral("items")).toArray())
        if (iv.toObject().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure"))
            mp = iv.toObject();
    vcheck(!mp.isEmpty(), QStringLiteral("[INDEPENDENT-PROCESS] stable objectId metric-pressure preserved"));
    if (!mp.isEmpty()) {
        const QString label = mp.value(QStringLiteral("label")).toString();
        vcheck(label == QStringLiteral("出口压力(合成输入改)"),
               QStringLiteral("[INDEPENDENT-PROCESS] synthetic keyboard label persisted: %1").arg(label));
        const double val = mp.value(QStringLiteral("properties")).toObject()
                              .value(QStringLiteral("value")).toDouble();
        vcheck(val > 4.199 && val < 4.201,
               QStringLiteral("[INDEPENDENT-PROCESS] synthetic keyboard value persisted: %1").arg(val));
        bool bindingFound = false;
        for (const QJsonValue& bv : mp.value(QStringLiteral("bindingModels")).toArray())
            if (bv.toObject().value(QStringLiteral("sourceRef")).toString().contains(QStringLiteral("压力读数")))
                bindingFound = true;
        vcheck(bindingFound, QStringLiteral("[INDEPENDENT-PROCESS] synthetic mouse binding submit persisted"));
    }
    std::printf(failures == 0 ? "INDEPENDENT-PROCESS VERIFY PASS\n" : "INDEPENDENT-PROCESS VERIFY FAIL (%d)\n", failures);
    return failures == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char** argv)
{
    if (argc >= 3 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--verify-reopen")) {
        QCoreApplication core(argc, argv);
        return verifyReopened(QString::fromLocal8Bit(argv[2]));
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
        invoke1(root, "activatePage", QVariant(QStringLiteral("P11")));
        QTest::qWait(700);
        QObject* canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("P11 canvas instantiated"));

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
            // 字段级错误：delegates 的父项 fieldError 非空。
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

        // ── 合成输入：P15 Binding 提交（真实鼠标链点击「添加绑定」）──
        QObject* panel = root->findChild<QObject*>(QStringLiteral("bindingActionsPanel"));
        check(panel != nullptr, QStringLiteral("real binding panel present in inspector"));
        root->setProperty("activeInspectorTab", QVariant(QStringLiteral("binding")));
        QTest::qWait(60);
        const QVariantList bpo = panel->property("bindingPropertyOptions").value<QVariantList>();
        check(bpo.size() > 0, QStringLiteral("binding panel exposes bindable properties: %1").arg(bpo.size()));
        const QString prop = bpo.first().toString();
        // [METHOD] 选择绑定属性与 Tag（ComboBox 不可键盘任意输入，走真实用户动作处理函数）。
        panel->setProperty("bindingProperty", QVariant(prop));
        QMetaObject::invokeMethod(panel, "bindingPropertyChangedByUser", Q_ARG(QString, prop));
        panel->setProperty("bindingTag", QVariant(QStringLiteral("S1.Sim.压力读数")));
        QMetaObject::invokeMethod(panel, "bindingTagChangedByUser", Q_ARG(QString, QStringLiteral("S1.Sim.压力读数")));
        // [SYNTHETIC-INPUT] 真实键入 sourcePath 到 TextField。
        QObject* srcField = panel->findChild<QObject*>(QStringLiteral("bindingSourcePathField"));
        check(srcField != nullptr, QStringLiteral("real binding sourcePath TextField exists"));
        if (srcField) {
            QQuickItem* si = qobject_cast<QQuickItem*>(srcField);
            si->forceActiveFocus();
            QTest::qWait(60);
            QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
            QTest::keyClick(window, Qt::Key_Delete);
            QTest::qWait(20);
            typeText(window, QStringLiteral("data.value"));
            QTest::qWait(20);
            QTest::keyClick(window, Qt::Key_Return);
            QTest::qWait(40);
        }
        // [SYNTHETIC-INPUT] 真实鼠标点击「添加绑定」按钮。
        QObject* applyBtn = panel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
        check(applyBtn != nullptr, QStringLiteral("real binding apply button present"));
        {
            QQuickItem* ab = qobject_cast<QQuickItem*>(applyBtn);
            const QPointF center = ab->mapToItem(ab->window()->contentItem(),
                                                QPointF(ab->width() / 2.0, ab->height() / 2.0));
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, center.toPoint());
            QTest::qWait(80);
        }
        const QVariantMap obs = root->property("objectBindings").toMap();
        const QString selId = root->property("selectedObjectId").toString();
        const QVariantList binds = obs.value(selId).value<QVariantList>();
        bool newBindOk = false;
        for (const QVariant& b : binds)
            if (b.toMap().value(QStringLiteral("sourceRef")).toString().contains(QStringLiteral("压力读数")))
                newBindOk = true;
        check(newBindOk, QStringLiteral("[SYNTHETIC-INPUT] real mouse click on 添加绑定 added Tag binding to selected object"));

        // ── 保存用户副本（受控补丁 + 权威落盘）──
        root->setProperty("currentProjectFilePath", QVariant(userCopy));
        QMetaObject::invokeMethod(canvas, "saveCanvasLayout");
        QTest::qWait(120);
    } // 销毁首个引擎/控制器

    // ── 进程内引擎/控制器销毁重建 + 磁盘恢复：核对合成输入编辑持久化 ──
    {
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        ProjectDocumentController controller;
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        if (engine.rootObjects().isEmpty()) { check(false, QStringLiteral("reopen shell root did not load")); return 1; }
        root = engine.rootObjects().constFirst();
        check(invoke1(root, "openProjectAt", QVariant(userCopy)), QStringLiteral("[IN-PROCESS-REBUILD] reopen user copy (engine/controller rebuild)"));
        QTest::qWait(700);
        QObject* canvas = findCanvas(root);
        const QVariantMap mp = findWidget(canvas, QStringLiteral("metric-pressure"));
        check(mp.value(QStringLiteral("label")).toString() == QStringLiteral("出口压力(合成输入改)"),
              QStringLiteral("[IN-PROCESS-REBUILD] preserves synthetic keyboard label: %1")
                  .arg(mp.value(QStringLiteral("label")).toString()));
        const double rv = mp.value(QStringLiteral("componentProperties")).toMap()
                             .value(QStringLiteral("value")).toDouble();
        check(rv > 4.199 && rv < 4.201,
              QStringLiteral("[IN-PROCESS-REBUILD] preserves synthetic keyboard value: %1").arg(rv));
        bool reopenBind = false;
        for (const QVariant& b : mp.value(QStringLiteral("bindingModels")).toList())
            if (b.toMap().value(QStringLiteral("sourceRef")).toString().contains(QStringLiteral("压力读数")))
                reopenBind = true;
        check(reopenBind, QStringLiteral("[IN-PROCESS-REBUILD] preserves synthetic mouse binding"));
    }

    // ── 真正独立子进程读盘验证（全新地址空间，不继承内存编辑状态）──
    {
        QProcess child;
        child.setProgram(QCoreApplication::applicationFilePath());
        child.setArguments({QStringLiteral("--verify-reopen"), userCopy});
        child.start();
        const bool finished = child.waitForFinished(30000);
        const QByteArray childOut = child.readAllStandardOutput();
        const QByteArray childErr = child.readAllStandardError();
        std::printf("%s", childOut.constData());
        if (!childErr.isEmpty()) std::fprintf(stderr, "%s", childErr.constData());
        check(finished && child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0,
              QStringLiteral("[INDEPENDENT-PROCESS] independent process reopened saved .hy: finished=%1 exit=%2")
                  .arg(finished).arg(child.exitCode()));
    }

    std::printf(g_failures == 0 ? "INSPECTOR-SYNTHETIC-INPUT PASS\n" : "INSPECTOR-SYNTHETIC-INPUT FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
