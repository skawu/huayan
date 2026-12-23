// #1177 PR#3077 审查整改：右侧检查器真实可操作验证（控件级真实路径）。
// 打开用户副本（安全，安装 SHA 不变）→ canvas 真实选中图元 → 经右栏真实控件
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
#include <QProcess>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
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

// ── 独立 OS 进程模式（--verify-reopen <path>）──
// 不构造 QGuiApplication / QML 引擎，只从磁盘读取 .hy 并校验。由父进程在
// 完全销毁自己的 QML 引擎与 Controller 后用 QProcess 启动，因此不共享任何内存状态。
int verifyReopenedProject(const QString& path)
{
    int failures = 0;
    auto vcheck = [&failures](bool ok, const QString& msg) {
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", msg.toUtf8().constData());
        if (!ok) ++failures;
    };

    QFile f(path);
    const bool readable = f.open(QIODevice::ReadOnly | QIODevice::Text);
    vcheck(readable, QStringLiteral("cross-process: .hy readable"));
    if (!readable) return 1;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    vcheck(!doc.isNull() && doc.isObject(), QStringLiteral("cross-process: canonical JSON parses"));
    if (doc.isNull() || !doc.isObject()) return 1;
    const QJsonObject root = doc.object();
    const QJsonObject meta = root.value(QStringLiteral("metadata")).toObject();
    const QJsonObject rev = root.value(QStringLiteral("revision")).toObject();
    vcheck(!meta.value(QStringLiteral("id")).toString().isEmpty(),
           QStringLiteral("cross-process: project identity preserved: %1").arg(meta.value(QStringLiteral("id")).toString()));
    vcheck(meta.value(QStringLiteral("name")).toString() == QStringLiteral("泵站监控样例工程"),
           QStringLiteral("cross-process: project name preserved"));
    vcheck(rev.value(QStringLiteral("sequence")).toInt() >= 1,
           QStringLiteral("cross-process: revision sequence advanced: %1").arg(rev.value(QStringLiteral("sequence")).toInt()));
    vcheck(!rev.value(QStringLiteral("parentRevision")).isNull(),
           QStringLiteral("cross-process: revision parent chain preserved"));

    const QJsonObject content = root.value(QStringLiteral("content")).toObject();
    vcheck(content.contains(QStringLiteral("presentation")) && content.contains(QStringLiteral("data")),
           QStringLiteral("cross-process: non-owned canonical slots preserved"));
    const QJsonObject pres = content.value(QStringLiteral("presentation")).toObject();
    const QJsonArray pages = pres.value(QStringLiteral("pages")).toArray();
    vcheck(pages.size() >= 1, QStringLiteral("cross-process: all pages present: %1").arg(pages.size()));
    if (pages.isEmpty()) return failures == 0 ? 0 : 1;
    const QJsonObject page0 = pages.at(0).toObject();
    vcheck(page0.value(QStringLiteral("id")).toString() == QStringLiteral("page-pump-station"),
           QStringLiteral("cross-process: stable page id preserved"));
    vcheck(page0.contains(QStringLiteral("background")),
           QStringLiteral("cross-process: unknown page extension preserved"));

    QJsonObject mp;
    const QJsonArray items = page0.value(QStringLiteral("items")).toArray();
    for (const QJsonValue& iv : items)
        if (iv.toObject().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure"))
            mp = iv.toObject();
    vcheck(!mp.isEmpty(), QStringLiteral("cross-process: stable objectId metric-pressure preserved"));
    vcheck(items.size() >= 6, QStringLiteral("cross-process: sibling objects not dropped: %1").arg(items.size()));
    if (!mp.isEmpty()) {
        vcheck(mp.value(QStringLiteral("label")).toString() == QStringLiteral("出口压力(右栏改)"),
               QStringLiteral("cross-process: label edit persisted: %1").arg(mp.value(QStringLiteral("label")).toString()));
        vcheck(mp.value(QStringLiteral("x")).toInt() == 640 && mp.value(QStringLiteral("width")).toInt() == 480,
               QStringLiteral("cross-process: geometry edit persisted"));
        const QJsonObject props = mp.value(QStringLiteral("properties")).toObject();
        vcheck(props.value(QStringLiteral("unit")).toString() == QStringLiteral("kPa"),
               QStringLiteral("cross-process: component property unit persisted"));
        const double val = props.value(QStringLiteral("value")).toDouble();
        vcheck(val > 3.749 && val < 3.751,
               QStringLiteral("cross-process: component property value persisted: %1").arg(val));
        vcheck(mp.contains(QStringLiteral("bindableProperties")),
               QStringLiteral("cross-process: unknown item extension preserved"));
        bool bindingFound = false;
        for (const QJsonValue& bv : mp.value(QStringLiteral("bindingModels")).toArray()) {
            const QJsonObject bm = bv.toObject();
            if (bm.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("probe.inspector.pressure")
                && bm.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
                && bm.value(QStringLiteral("sourcePath")).toString() == QStringLiteral("value"))
                bindingFound = true;
        }
        vcheck(bindingFound, QStringLiteral("cross-process: exact BindingModel triple persisted"));
    }

    // 负例：缺失源与损坏 canonical 必须 fail-closed，绝不静默回退。
    ProjectDocumentController checker;
    vcheck(checker.loadProject(path + QStringLiteral(".does-not-exist")).isEmpty(),
           QStringLiteral("cross-process negative: missing source fails closed"));
    const QString corruptPath = path + QStringLiteral(".corrupt.hy");
    {
        QFile bad(corruptPath);
        if (bad.open(QIODevice::WriteOnly | QIODevice::Text))
            bad.write("{\"schemaVersion\":\"2.0\",\"metadata\":{},\"revision\":{},\"content\":{\"presentation\":{oops");
    }
    vcheck(checker.loadProject(corruptPath).isEmpty(),
           QStringLiteral("cross-process negative: corrupt canonical fails closed"));
    QFile::remove(corruptPath);

    std::printf(failures == 0 ? "CROSS-PROCESS VERIFY PASS\n" : "CROSS-PROCESS VERIFY FAIL (%d)\n", failures);
    return failures == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    // 子进程验证模式：纯 C++ 读盘，不加载任何 QML。
    if (argc >= 3 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--verify-reopen")) {
        QCoreApplication core(argc, argv);
        return verifyReopenedProject(QString::fromLocal8Bit(argv[2]));
    }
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
    // 用户副本（模拟产品 welcome「样例」的安全复制，保存只写副本）。
    const QString userCopy = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-inspector-usercopy.hy");
    QFile::remove(userCopy);
    check(QFile::copy(src, userCopy), QStringLiteral("create user copy: %1").arg(userCopy));

    const QString installSha = sha256(src);
    QObject* root = nullptr;
    {
        // Context object must outlive the QML engine and its loaded objects.
        ProjectDocumentController controller;
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        if (engine.rootObjects().isEmpty()) { check(false, QStringLiteral("shell root did not load")); return 1; }
        root = engine.rootObjects().constFirst();
        if (root == nullptr || root->objectName() != QStringLiteral("HyDesignerShell")) {
            check(false, QStringLiteral("root not HyDesignerShell")); return 1;
        }

        // 打开用户副本并路由到 canvas（真实壳路由）。
        check(QFile::exists(userCopy), QStringLiteral("user copy exists"));
        const bool opened = invoke1(root, "openProjectAt", QVariant(userCopy));
        check(opened, QStringLiteral("openProjectAt(userCopy)"));
        invoke1(root, "activatePage", QVariant(QStringLiteral("canvas")));
        QTest::qWait(700);
        QObject* canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("canvas canvas instantiated"));
        if (!canvas) return 1;

        // 反假阳性：样例工程已带 pressure 绑定；先经真实入口建立独立点位，
        // 之后只认这个新点位的完整三元组，旧绑定不能让测试误通过。
        const QString probeTag = QStringLiteral("probe.inspector.pressure");
        QVariantMap probeTagDef;
        probeTagDef.insert(QStringLiteral("name"), probeTag);
        probeTagDef.insert(QStringLiteral("dataType"), QStringLiteral("double"));
        probeTagDef.insert(QStringLiteral("unit"), QStringLiteral("kPa"));
        probeTagDef.insert(QStringLiteral("description"), QStringLiteral("检查器绑定反假阳性探针"));
        QVariant tagAdded;
        const bool tagAddedOk = QMetaObject::invokeMethod(root, "addProjectTag",
            Q_RETURN_ARG(QVariant, tagAdded), Q_ARG(QVariant, QVariant::fromValue(probeTagDef)));
        check(tagAddedOk && tagAdded.isValid() && tagAdded.toBool(),
              QStringLiteral("create distinct canonical tag via addProjectTag: %1").arg(probeTag));
        QTest::qWait(80);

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

        // ── 契约 4：按 schema 显式输入校验，非法值不得写入工程权威 ──
        QObject* valueFieldForInvalid = fieldByName(QStringLiteral("inspProp_value"));
        if (valueFieldForInvalid) {
            const QStringList invalidTexts = {QStringLiteral(""), QStringLiteral("abc"), QStringLiteral("NaN")};
            for (const QString& bad : invalidTexts) {
                valueFieldForInvalid->setProperty("text", QVariant(bad));
                emitSignal(valueFieldForInvalid, "editingFinished");
                QTest::qWait(20);
                const double vBad = controller.editingItem(QStringLiteral("metric-pressure"))
                        .value(QStringLiteral("properties")).toMap()
                        .value(QStringLiteral("value")).toDouble();
                check(vBad > 3.749 && vBad < 3.751,
                      QStringLiteral("schema rejects invalid double '%1' (no 0/NaN written): value=%2")
                          .arg(bad).arg(vBad));
            }
            bool errorShown = false;
            for (int i = 0; i < delegateCount; ++i) {
                QQuickItem* d = delegateAt(i);
                if (d && !d->property("fieldError").toString().isEmpty()) errorShown = true;
            }
            check(errorShown, QStringLiteral("invalid input surfaces a visible field-level error"));
            check(valueFieldForInvalid->property("text").toString() == QStringLiteral("3.75"),
                  QStringLiteral("invalid input restores last valid value in the field: %1")
                      .arg(valueFieldForInvalid->property("text").toString()));
        }
        // 函数级覆盖 int / bool 分支（QML 校验函数由真实壳暴露）。
        auto schemaValidate = [root](const QString& vt, const QString& text) -> QVariantMap {
            QVariantMap desc;
            desc[QStringLiteral("valueType")] = vt;
            QVariant ret;
            QMetaObject::invokeMethod(root, "validatePropertyInput",
                                      Q_RETURN_ARG(QVariant, ret),
                                      Q_ARG(QVariant, QVariant(desc)),
                                      Q_ARG(QVariant, QVariant(text)));
            return ret.toMap();
        };
        check(!schemaValidate(QStringLiteral("int"), QStringLiteral("1.5"))
                   .value(QStringLiteral("ok")).toBool(),
              QStringLiteral("int rejects fractional input"));
        check(!schemaValidate(QStringLiteral("bool"), QStringLiteral("yes"))
                   .value(QStringLiteral("ok")).toBool(),
              QStringLiteral("bool rejects arbitrary text (no silent false)"));
        check(!schemaValidate(QStringLiteral("double"), QStringLiteral(""))
                   .value(QStringLiteral("ok")).toBool(),
              QStringLiteral("double rejects empty string (no silent 0)"));
        check(schemaValidate(QStringLiteral("bool"), QStringLiteral("false"))
                  .value(QStringLiteral("ok")).toBool()
              && !schemaValidate(QStringLiteral("bool"), QStringLiteral("false"))
                     .value(QStringLiteral("value")).toBool(),
              QStringLiteral("bool accepts false as a real boolean"));

        // ── Binding 页：经真实绑定面板输入 Tag ──
        QObject* panel = root->findChild<QObject*>(QStringLiteral("bindingActionsPanel"));
        check(panel != nullptr, QStringLiteral("real binding panel present in inspector"));
        root->setProperty("activeInspectorTab", QVariant(QStringLiteral("binding")));
        QTest::qWait(40);
        // 取面板暴露的第一个可绑定属性作为 targetProperty。
        const QVariantList bpo = panel->property("bindingPropertyOptions").value<QVariantList>();
        check(bpo.contains(QVariant(QStringLiteral("value")))
              && bpo.contains(QVariant(QStringLiteral("status")))
              && !bpo.contains(QVariant(QStringLiteral("pressure"))),
              QStringLiteral("binding dropdown exposes formal metric-card targets, not legacy pressure extension"));
        // 正式指标卡的检查器绑定目标是 value；样例遗留的 pressure 属性不能当目标。
        const QString prop = QStringLiteral("value");
        panel->setProperty("bindingProperty", QVariant(prop));
        QMetaObject::invokeMethod(panel, "bindingPropertyChangedByUser",
                                  Q_ARG(QString, prop));
        panel->setProperty("bindingTag", QVariant(probeTag));
        QMetaObject::invokeMethod(panel, "bindingTagChangedByUser",
                                  Q_ARG(QString, probeTag));
        QObject* sourcePathField = panel->findChild<QObject*>(QStringLiteral("bindingSourcePathField"));
        check(sourcePathField != nullptr, QStringLiteral("real sourcePath field exists"));
        sourcePathField->setProperty("text", QVariant(QStringLiteral("value")));
        QTest::qWait(40);
        check(panel->property("bindingSourcePath").toString() == QStringLiteral("value")
              && panel->property("bindingSourcePathEditState").toInt() == 2,
              QStringLiteral("sourcePath user edit enters modified state"));
        QObject* applyBtn = panel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
        check(applyBtn != nullptr, QStringLiteral("real binding apply button present"));
        emitSignal(applyBtn, "clicked");              // 等同用户点击「添加绑定」→ commitBinding
        QTest::qWait(40);
        check(root->property("selectedObjectId").toString() == QStringLiteral("metric-pressure"),
              QStringLiteral("binding submit keeps selected object identity"));
        check(panel->property("bindingFallbackError").toString().isEmpty(),
              QStringLiteral("binding submit has no fallback error"));

        const QVariantMap obs = root->property("objectBindings").toMap();
        const QString selId = root->property("selectedObjectId").toString();
        const QVariantList binds = obs.value(selId).value<QVariantList>();
        bool newBindOk = false;
        for (const QVariant& b : binds) {
            const QVariantMap bm = b.toMap();
            if (bm.value(QStringLiteral("sourceRef")).toString() == probeTag
                && bm.value(QStringLiteral("targetProperty")).toString() == prop
                && bm.value(QStringLiteral("sourcePath")).toString() == QStringLiteral("value"))
                newBindOk = true;
        }
        check(newBindOk, QStringLiteral("real binding panel wrote exact sourceRef/targetProperty/sourcePath triple"));

        // ── 保存用户副本 ──
        root->setProperty("currentProjectFilePath", QVariant(userCopy));
        QVariant saveRet;
        const bool saved = QMetaObject::invokeMethod(root, "saveActivePage",
            Q_RETURN_ARG(QVariant, saveRet));
        check(saved && saveRet.toBool(), QStringLiteral("save via shell authority before reopen"));
        QTest::qWait(120);
    } // 完全销毁壳 + 引擎

    // ── 重开同一用户工程 ──
    {
        // Context object must outlive the QML engine and its loaded objects.
        ProjectDocumentController controller;
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        if (engine.rootObjects().isEmpty()) { check(false, QStringLiteral("reopen shell root did not load")); return 1; }
        root = engine.rootObjects().constFirst();
        const bool reopened = invoke1(root, "openProjectAt", QVariant(userCopy));
        check(reopened, QStringLiteral("reopen user copy"));
        // openProjectAt 按产品流程落在工程概览；画布由 ensureCanvasLoaded 投影。
        check(invoke1(root, "activatePage", QVariant(QStringLiteral("canvas"))),
              QStringLiteral("reopen enters canvas workspace"));
        QTest::qWait(700);
        QObject* canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("reopen canvas instantiated"));
        if (!canvas) return 1;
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
        for (const QVariant& b : allBinds) {
            const QVariantMap bm = b.toMap();
            if (bm.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("probe.inspector.pressure")
                && bm.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
                && bm.value(QStringLiteral("sourcePath")).toString() == QStringLiteral("value"))
                reopenBindOk = true;
        }
        check(reopenBindOk, QStringLiteral("reopen preserves exact Tag binding triple"));
    }

    // ── 独立 OS 进程读盘验证（不是同进程重建 QML 引擎）──
    // 上面的重开与此处子进程都发生在父进程 QML 引擎完全销毁之后；子进程是
    // 全新地址空间，只从磁盘 .hy 读取，不继承任何内存编辑状态。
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
              QStringLiteral("independent process reopened saved .hy: finished=%1 exit=%2")
                  .arg(finished).arg(child.exitCode()));
    }

    // ── #1177 Review A/B 契约正反例（独立 Controller，不污染主流程）──
    // 证明保存时陈旧 QML 投影不能反向覆盖 C++ 权威，且过期修订被拒绝。
    {
        ProjectDocumentController authority;
        QVariantMap itemA;
        itemA[QStringLiteral("id")] = QStringLiteral("obj-a");
        itemA[QStringLiteral("type")] = QStringLiteral("Button");
        itemA[QStringLiteral("label")] = QStringLiteral("已改标题");
        itemA[QStringLiteral("x")] = 640;
        itemA[QStringLiteral("width")] = 480;
        itemA[QStringLiteral("unknownExt")] = QStringLiteral("keep-me");
        QVariantMap props;
        props[QStringLiteral("unit")] = QStringLiteral("kPa");
        props[QStringLiteral("value")] = 3.75;
        itemA[QStringLiteral("properties")] = props;
        QVariantMap itemB;
        itemB[QStringLiteral("id")] = QStringLiteral("obj-b");
        itemB[QStringLiteral("label")] = QStringLiteral("B");
        QVariantMap page;
        page[QStringLiteral("id")] = QStringLiteral("page-1");
        page[QStringLiteral("pageExt")] = QStringLiteral("keep-page");
        page[QStringLiteral("items")] = QVariantList{itemA, itemB};
        QVariantMap proj;
        proj[QStringLiteral("projectId")] = QStringLiteral("pid-1");
        proj[QStringLiteral("pages")] = QVariantList{page};
        QVariantMap doc;
        doc[QStringLiteral("project")] = proj;
        doc[QStringLiteral("metadata")] = QVariantMap{{QStringLiteral("name"), QStringLiteral("契约工程")}};
        check(authority.beginEditing(doc), QStringLiteral("A/B: beginEditing establishes authority"));
        const int rev0 = authority.editingRevision();

        // 陈旧 QML 快照：几何/属性是旧值，只带 QML 独有的新 Binding 投影。
        QVariantMap staleItem;
        staleItem[QStringLiteral("id")] = QStringLiteral("obj-a");
        staleItem[QStringLiteral("label")] = QStringLiteral("旧标题");
        staleItem[QStringLiteral("x")] = 1;
        QVariantMap staleBind;
        staleBind[QStringLiteral("sourceRef")] = QStringLiteral("stale.tag");
        staleBind[QStringLiteral("targetProperty")] = QStringLiteral("value");
        staleItem[QStringLiteral("bindings")] = QVariantList{staleBind};
        QVariantMap stalePage;
        stalePage[QStringLiteral("id")] = QStringLiteral("page-1");
        stalePage[QStringLiteral("items")] = QVariantList{staleItem};
        QVariantMap staleProj;
        staleProj[QStringLiteral("pages")] = QVariantList{stalePage};
        QVariantMap staleDoc;
        staleDoc[QStringLiteral("project")] = staleProj;

        // 反例 1：过期修订必须拒绝，且权威一字不变。
        check(!authority.applyUiProjectionPatch(staleDoc, rev0 - 1),
              QStringLiteral("A: stale-revision save patch rejected (fail-closed)"));
        const QVariantMap afterReject = authority.editingItem(QStringLiteral("obj-a"));
        check(afterReject.value(QStringLiteral("label")).toString() == QStringLiteral("已改标题")
              && afterReject.value(QStringLiteral("x")).toInt() == 640,
              QStringLiteral("A: rejected patch leaves authority unchanged"));

        // 正例：当前修订只合并 Binding 投影，几何/属性/未知扩展/兄弟对象/页面扩展全部保留。
        check(authority.applyUiProjectionPatch(staleDoc, authority.editingRevision()),
              QStringLiteral("A: current-revision save patch accepted"));
        const QVariantMap afterPatch = authority.editingItem(QStringLiteral("obj-a"));
        check(afterPatch.value(QStringLiteral("label")).toString() == QStringLiteral("已改标题"),
              QStringLiteral("A: stale label cannot overwrite authority"));
        check(afterPatch.value(QStringLiteral("x")).toInt() == 640,
              QStringLiteral("A: stale geometry cannot overwrite authority"));
        check(afterPatch.value(QStringLiteral("properties")).toMap()
                  .value(QStringLiteral("unit")).toString() == QStringLiteral("kPa"),
              QStringLiteral("A: stale properties cannot overwrite authority"));
        check(afterPatch.value(QStringLiteral("unknownExt")).toString() == QStringLiteral("keep-me"),
              QStringLiteral("A: item unknown extension preserved"));
        check(!authority.editingItem(QStringLiteral("obj-b")).isEmpty(),
              QStringLiteral("A: sibling object preserved"));
        check(afterPatch.value(QStringLiteral("bindings")).toList().size() == 1
              && afterPatch.value(QStringLiteral("bindings")).toList().first().toMap()
                     .value(QStringLiteral("sourceRef")).toString() == QStringLiteral("stale.tag"),
              QStringLiteral("A: QML-only binding projection merged"));
        const QVariantList pagesAfter = authority.editingDocument()
                .value(QStringLiteral("project")).toMap().value(QStringLiteral("pages")).toList();
        check(pagesAfter.first().toMap().value(QStringLiteral("pageExt")).toString()
                  == QStringLiteral("keep-page"),
              QStringLiteral("A: page unknown extension preserved"));
        check(authority.editingRevision() > rev0,
              QStringLiteral("A: accepted patch advances revision"));

        // 反例 2：过期修订的整页同步被拒绝；空投影不得清空有对象的页。
        check(!authority.syncEditingPageItems(QStringLiteral("page-1"),
                                              QVariantList{afterPatch},
                                              authority.editingRevision() - 1),
              QStringLiteral("B: stale-revision page sync rejected"));
        check(!authority.syncEditingPageItems(QStringLiteral("page-1"), QVariantList{},
                                              authority.editingRevision()),
              QStringLiteral("B: empty projection cannot wipe populated page"));
        check(!authority.editingItem(QStringLiteral("obj-a")).isEmpty(),
              QStringLiteral("B: objects survive rejected syncs"));
    }

    // 安全：安装样例 SHA 不变（保存只写用户副本）。
    const QString installSha2 = sha256(src);
    check(installSha == installSha2, QStringLiteral("install sample SHA unchanged after edit (secure copy)"));

    std::printf(g_failures == 0 ? "INSPECTOR-EDIT PASS\n" : "INSPECTOR-EDIT FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
