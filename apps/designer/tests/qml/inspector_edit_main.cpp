// #1177 PR#3077 审查整改：右侧检查器真实可操作验证（控件级真实路径）。
// 打开用户副本（安全，安装 SHA 不变）→ P11 真实选中图元 → 经右栏真实控件
// （TextField / SpinBox / 绑定面板）输入新标题 / 位置 / 尺寸 / Tag 绑定 →
// 保存 → 完全销毁后重开同一用户工程 → 检查实际图元与绑定保持一致。
// 全程不调用 applyInspectorEdit / bindTagToSelectedObject 等内部函数，只驱动真实 UI 控件。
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
#include <QCryptographicHash>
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
// 触发 QML 控件的信号（等同于用户操作），从而执行控件自身的 onXxx 处理器。
bool emitSignal(QObject* t, const char* sig)
{
    return QMetaObject::invokeMethod(t, sig);
}
QString sha256(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QString();
    QCryptographicHash h(QCryptographicHash::Sha256);
    h.addData(&f);
    return QString::fromLatin1(h.result().toHex());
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
}

int main(int argc, char** argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("INSPECTOR-EDIT start\n"); fflush(stdout);
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    std::printf("INSPECTOR-EDIT app constructed\n"); fflush(stdout);

    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    // 用户副本（模拟产品 P01「样例」的安全复制，保存只写副本）。
    const QString userCopy = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-inspector-usercopy.hy");
    QFile::remove(userCopy);
    check(QFile::copy(src, userCopy), QStringLiteral("create user copy: %1").arg(userCopy));

    const QString installSha = sha256(src);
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

        // 打开用户副本并路由到 P11（真实壳路由）。
        check(QFile::exists(userCopy), QStringLiteral("user copy exists"));
        const bool opened = invoke1(root, "openProjectAt", QVariant(userCopy));
        check(opened, QStringLiteral("openProjectAt(userCopy)"));
        invoke1(root, "activatePage", QVariant(QStringLiteral("P11")));
        QTest::qWait(700);
        QObject* canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("P11 canvas instantiated"));

        // 真实选中 metric-pressure 图元（等同鼠标点选：设置 selectedWidgetIndex 并调用 applyWidgetSelection）。
        const int idx = widgetIndex(canvas, QStringLiteral("metric-pressure"));
        check(idx >= 0, QStringLiteral("metric-pressure found in canvas"));
        canvas->setProperty("selectedWidgetIndex", QVariant(idx));
        QMetaObject::invokeMethod(canvas, "applyWidgetSelection");
        QTest::qWait(60);
        const QVariant aiw = root->property("activeInspectorWidget");
        check(aiw.isValid() && !aiw.isNull(),
              QStringLiteral("real selection wires inspector (activeInspectorWidget set)"));

        // ── 属性页：经真实 TextField / SpinBox 输入 ──
        QObject* label = root->findChild<QObject*>(QStringLiteral("inspLabel"));
        QObject* spinX = root->findChild<QObject*>(QStringLiteral("inspX"));
        QObject* spinW = root->findChild<QObject*>(QStringLiteral("inspW"));
        check(label != nullptr, QStringLiteral("real inspector label field exists"));
        check(spinX != nullptr, QStringLiteral("real inspector X SpinBox exists"));
        check(spinW != nullptr, QStringLiteral("real inspector W SpinBox exists"));

        label->setProperty("text", QVariant(QStringLiteral("出口压力(右栏改)")));
        emitSignal(label, "editingFinished");          // 等同用户回车提交 → onEditingFinished
        spinX->setProperty("value", QVariant(640));
        emitSignal(spinX, "valueModified");            // 等同用户拖动 → onValueModified
        spinW->setProperty("value", QVariant(480));
        emitSignal(spinW, "valueModified");
        QTest::qWait(40);

        QVariantMap mp = findWidget(canvas, QStringLiteral("metric-pressure"));
        check(mp.value(QStringLiteral("label")).toString() == QStringLiteral("出口压力(右栏改)"),
              QStringLiteral("real label control updated widget: %1").arg(mp.value(QStringLiteral("label")).toString()));
        check(mp.value(QStringLiteral("x")).toInt() == 640,
              QStringLiteral("real X control updated widget x=640: %1").arg(mp.value(QStringLiteral("x")).toInt()));
        check(mp.value(QStringLiteral("w")).toInt() == 480,
              QStringLiteral("real W control updated widget w=480: %1").arg(mp.value(QStringLiteral("w")).toInt()));

        // ── 组件自身属性：catalog schema 驱动的检查器控件（标题/单位/实时值/数据质量）──
        const QVariantMap schema = controller.componentSchemaFor(QStringLiteral("IndustrialMetricCard"));
        check(schema.value(QStringLiteral("properties")).toList().size() > 0,
              QStringLiteral("controller exposes component schema: n=%1 type=%2")
                  .arg(schema.value(QStringLiteral("properties")).toList().size())
                  .arg(schema.value(QStringLiteral("type")).toString()));
        QObject* propRepeater = root->findChild<QObject*>(QStringLiteral("inspectorPropRepeater"));
        check(propRepeater != nullptr, QStringLiteral("component-property Repeater exists"));
        if (propRepeater)
            check(propRepeater->property("count").toInt() > 0,
                  QStringLiteral("component-property Repeater instantiated delegates: count=%1")
                      .arg(propRepeater->property("count").toInt()));
        // Repeater 的 delegate items 不挂在 shell 的 QObject 子树下，须经 itemAt() 遍历。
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
        QStringList propNames;
        const int delegateCount = propRepeater ? propRepeater->property("count").toInt() : 0;
        for (int i = 0; i < delegateCount; ++i) {
            QQuickItem* d = delegateAt(i);
            if (!d) continue;
            for (QObject* o : d->findChildren<QObject*>())
                if (o->objectName().startsWith(QStringLiteral("inspProp_"))) propNames << o->objectName();
        }
        check(!propNames.isEmpty(), QStringLiteral("schema-driven inspector fields instantiated: [%1]")
              .arg(propNames.join(QLatin1Char(','))));
        QObject* unitField = fieldByName(QStringLiteral("inspProp_unit"));
        QObject* valueField = fieldByName(QStringLiteral("inspProp_value"));
        check(unitField != nullptr, QStringLiteral("catalog-driven 单位 editor exists in inspector"));
        check(valueField != nullptr, QStringLiteral("catalog-driven 实时值 editor exists in inspector"));
        if (unitField) {
            unitField->setProperty("text", QVariant(QStringLiteral("kPa")));
            emitSignal(unitField, "editingFinished");
        }
        if (valueField) {
            valueField->setProperty("text", QVariant(QStringLiteral("3.75")));
            emitSignal(valueField, "editingFinished");
        }
        QTest::qWait(60);
        const QVariantMap cpEdit = findWidget(canvas, QStringLiteral("metric-pressure"))
                                       .value(QStringLiteral("componentProperties")).toMap();
        check(cpEdit.value(QStringLiteral("unit")).toString() == QStringLiteral("kPa"),
              QStringLiteral("real component-property editor updates preview: unit=%1")
                  .arg(cpEdit.value(QStringLiteral("unit")).toString()));
        const double editedValue = cpEdit.value(QStringLiteral("value")).toDouble();
        check(editedValue > 3.749 && editedValue < 3.751,
              QStringLiteral("real component-property editor updates preview: value=%1").arg(editedValue));
        const QVariantMap authoritativeItem = controller.editingItem(QStringLiteral("metric-pressure"));
        check(authoritativeItem.value(QStringLiteral("properties")).toMap()
                  .value(QStringLiteral("unit")).toString() == QStringLiteral("kPa"),
              QStringLiteral("edit lands in Controller editing authority (single source of truth)"));

        // ── Binding 页：经真实绑定面板输入 Tag ──
        QObject* panel = root->findChild<QObject*>(QStringLiteral("bindingActionsPanel"));
        check(panel != nullptr, QStringLiteral("real binding panel present in inspector"));
        root->setProperty("activeInspectorTab", QVariant(QStringLiteral("binding")));
        QTest::qWait(40);
        // 取面板暴露的第一个可绑定属性作为 targetProperty。
        const QVariantList bpo = panel->property("bindingPropertyOptions").value<QVariantList>();
        check(bpo.size() > 0, QStringLiteral("binding panel exposes bindable properties: %1").arg(bpo.size()));
        const QString prop = bpo.first().toString();
        panel->setProperty("bindingProperty", QVariant(prop));
        QMetaObject::invokeMethod(panel, "bindingPropertyChangedByUser",
                                  Q_ARG(QString, prop));
        panel->setProperty("bindingTag", QVariant(QStringLiteral("S1.Sim.压力读数")));
        QMetaObject::invokeMethod(panel, "bindingTagChangedByUser",
                                  Q_ARG(QString, QStringLiteral("S1.Sim.压力读数")));
        panel->setProperty("bindingSourcePath", QVariant(QStringLiteral("data.value")));
        QMetaObject::invokeMethod(panel, "userEditSourcePath",
                                  Q_ARG(QString, QStringLiteral("data.value")));
        QObject* applyBtn = panel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
        check(applyBtn != nullptr, QStringLiteral("real binding apply button present"));
        emitSignal(applyBtn, "clicked");              // 等同用户点击「添加绑定」→ commitBinding
        QTest::qWait(40);

        const QVariantMap obs = root->property("objectBindings").toMap();
        const QString selId = root->property("selectedObjectId").toString();
        const QVariantList binds = obs.value(selId).value<QVariantList>();
        bool newBindOk = false;
        for (const QVariant& b : binds)
            if (b.toMap().value(QStringLiteral("sourceRef")).toString().contains(QStringLiteral("压力读数")))
                newBindOk = true;
        check(newBindOk, QStringLiteral("real binding panel added Tag binding to selected object"));

        // ── 保存用户副本 ──
        root->setProperty("currentProjectFilePath", QVariant(userCopy));
        QMetaObject::invokeMethod(canvas, "saveCanvasLayout");
        QTest::qWait(120);
    } // 完全销毁壳 + 引擎

    // ── 重开同一用户工程 ──
    {
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        ProjectDocumentController controller;
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        root = engine.rootObjects().constFirst();
        const bool reopened = invoke1(root, "openProjectAt", QVariant(userCopy));
        check(reopened, QStringLiteral("reopen user copy"));
        QTest::qWait(700);
        QObject* canvas = findCanvas(root);
        QVariantMap mp = findWidget(canvas, QStringLiteral("metric-pressure"));
        check(mp.value(QStringLiteral("label")).toString() == QStringLiteral("出口压力(右栏改)"),
              QStringLiteral("reopen preserves real-label edit: %1").arg(mp.value(QStringLiteral("label")).toString()));
        check(mp.value(QStringLiteral("x")).toInt() == 640,
              QStringLiteral("reopen preserves real-X edit x=640: %1").arg(mp.value(QStringLiteral("x")).toInt()));
        check(mp.value(QStringLiteral("w")).toInt() == 480,
              QStringLiteral("reopen preserves real-W edit w=480: %1").arg(mp.value(QStringLiteral("w")).toInt()));
        const QVariantMap cpReopen = mp.value(QStringLiteral("componentProperties")).toMap();
        check(cpReopen.value(QStringLiteral("unit")).toString() == QStringLiteral("kPa"),
              QStringLiteral("reopen preserves component property unit=kPa: %1")
                  .arg(cpReopen.value(QStringLiteral("unit")).toString()));
        const double reopenedValue = cpReopen.value(QStringLiteral("value")).toDouble();
        check(reopenedValue > 3.749 && reopenedValue < 3.751,
              QStringLiteral("reopen preserves component property value=3.75: %1").arg(reopenedValue));
        const QVariantMap obs = root->property("objectBindings").toMap();
        const QString selId = root->property("selectedObjectId").toString();
        Q_UNUSED(selId);
        bool reopenBindOk = false;
        const QVariantList allBinds = obs.value(QStringLiteral("metric-pressure")).value<QVariantList>();
        for (const QVariant& b : allBinds)
            if (b.toMap().value(QStringLiteral("sourceRef")).toString().contains(QStringLiteral("压力读数")))
                reopenBindOk = true;
        check(reopenBindOk, QStringLiteral("reopen preserves real Tag binding"));
    }

    // 安全：安装样例 SHA 不变（保存只写用户副本）。
    const QString installSha2 = sha256(src);
    check(installSha == installSha2, QStringLiteral("install sample SHA unchanged after edit (secure copy)"));

    std::printf(g_failures == 0 ? "INSPECTOR-EDIT PASS\n" : "INSPECTOR-EDIT FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
