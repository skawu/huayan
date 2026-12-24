// #1177 / PR #3109 连续工程旅程证据（Owner 2026-11-26 唯一缺口）。
// 同一工程、同一会话、同一候选：工业对象/应用 → 成员连接新增/配置/删除 →
// 画布属性/绑定 → 真实校验错误定位 → 保存 → 完全退出 → 独立进程重开。
// 证据等级：CONNECT 创建/配置/删除为真实按钮点击；画布编辑为真实键盘/鼠标；
// 校验错误由生产 C++ 校验器基于当前工程事实生成；文件选择仍用 openProjectAt 替身。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QKeyEvent>
#include <QMetaObject>
#include <QObject>
#include <QPointF>
#include <QProcess>
#include <QSGRendererInterface>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QString>
#include <QTest>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <cstdio>
#include <cstdlib>
#include "hytestprocessexit.h"

#include "projectdocumentcontroller.h"

namespace {
int g_failures = 0;
void check(bool ok, const char* what)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++g_failures;
}

QVariantList callList(QObject* o, const char* m)
{
    QVariantList out;
    QMetaObject::invokeMethod(o, m, Qt::DirectConnection, Q_RETURN_ARG(QVariantList, out));
    return out;
}

QVariantMap findById(const QVariantList& list, const QString& id)
{
    for (const QVariant& v : list)
        if (v.toMap().value(QStringLiteral("id")).toString() == id) return v.toMap();
    return QVariantMap();
}

QQuickItem* findVisibleItem(QObject* root, const QString& objectName)
{
    const QList<QObject*> children = root ? root->findChildren<QObject*>(objectName) : QList<QObject*>();
    for (QObject* o : children) {
        auto* item = qobject_cast<QQuickItem*>(o);
        if (item && item->isVisible() && item->width() > 1 && item->height() > 1) return item;
    }
    return nullptr;
}

QQuickItem* findVisibleByPlaceholder(QObject* root, const QString& needle)
{
    if (!root) return nullptr;
    const QList<QObject*> children = root->findChildren<QObject*>();
    for (QObject* o : children) {
        auto* item = qobject_cast<QQuickItem*>(o);
        if (!item || !item->isVisible() || item->width() < 1 || item->height() < 1) continue;
        if (item->property("placeholderText").toString().contains(needle)) return item;
    }
    return nullptr;
}

bool realClick(QQuickWindow* window, QQuickItem* item)
{
    if (!window || !item || !item->isVisible()) return false;
    const bool enabled = item->property("enabled").isValid()
        ? item->property("enabled").toBool() : true;
    if (!enabled) return false;
    const QPointF p = item->mapToItem(window->contentItem(),
        QPointF(item->width() / 2, item->height() / 2));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, p.toPoint());
    QTest::qWait(150);
    return true;
}

void typeInto(QQuickWindow* window, QQuickItem* field, const QString& text)
{
    if (!field) return;
    field->forceActiveFocus();
    QTest::qWait(60);
    QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(window, Qt::Key_Delete);
    for (const QChar& ch : text) {
        QCoreApplication::postEvent(window, new QKeyEvent(QEvent::KeyPress,
            Qt::Key_unknown, Qt::NoModifier, QString(ch)));
        QCoreApplication::postEvent(window, new QKeyEvent(QEvent::KeyRelease,
            Qt::Key_unknown, Qt::NoModifier, QString(ch)));
        QCoreApplication::processEvents();
    }
    QTest::qWait(80);
    QTest::keyClick(window, Qt::Key_Return);
    QTest::qWait(120);
}

void collectBindingSources(const QVariant& value, QStringList& sources)
{
    if (value.typeId() == QMetaType::QVariantList) {
        const QVariantList list = value.toList();
        for (const QVariant& item : list) collectBindingSources(item, sources);
        return;
    }
    const QVariantMap map = value.toMap();
    if (!map.isEmpty()) {
        const QString ref = map.value(QStringLiteral("sourceRef")).toString();
        const QString target = map.value(QStringLiteral("targetProperty")).toString();
        const QString path = map.value(QStringLiteral("sourcePath")).toString();
        if (!ref.isEmpty() && !target.isEmpty()) sources.append(ref + QStringLiteral("->") + target + QStringLiteral("@") + path);
        return;
    }
    sources.append(value.toString());
}

int verifyReopen(const QString& path, const QString& objectId, const QString& appId,
                 const QString& bindingTarget)
{
    int failures = 0;
    auto vc = [&](bool ok, const char* msg) {
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", msg);
        if (!ok) ++failures;
    };
    QFile f(path);
    vc(f.open(QIODevice::ReadOnly | QIODevice::Text), "[REOPEN] .hy readable");
    f.close();

    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    int childArgc = 1;
    char childArg0[] = "verify";
    char* childArgv[] = { childArg0 };
    QGuiApplication app(childArgc, childArgv);
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        vc(false, "[REOPEN] production shell loaded");
        return 1;
    }
    QObject* root = engine.rootObjects().constFirst();
    auto* window = qobject_cast<QQuickWindow*>(root);
    window->setWidth(1920);
    window->setHeight(1080);
    window->show();
    vc(QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(path))),
       "[REOPEN] production shell openProjectAt(saved .hy)");
    QTest::qWait(500);
    vc(controller.hasEditingSession(), "[REOPEN] real controller editing session established");

    bool objectRestored = false;
    for (const QVariant& o : callList(&controller, "editingObjectInstances"))
        if (o.toMap().value(QStringLiteral("id")).toString() == objectId
                && o.toMap().value(QStringLiteral("name")).toString() == QStringLiteral("连续旅程对象"))
            objectRestored = true;
    vc(objectRestored, "[REOPEN] exact journey object stable ID/name restored");

    bool appRestored = false;
    for (const QVariant& a : callList(&controller, "editingApplicationInstances"))
        if (a.toMap().value(QStringLiteral("id")).toString() == appId
                && a.toMap().value(QStringLiteral("name")).toString() == QStringLiteral("连续旅程应用"))
            appRestored = true;
    vc(appRestored, "[REOPEN] exact journey application stable ID/name restored");

    const QVariantList pages = controller.editingDocument().value(QStringLiteral("project")).toMap()
        .value(QStringLiteral("pages")).toList();
    bool labelRestored = false;
    bool bindingRestored = false;
    for (const QVariant& pv : pages) {
        const QVariantList items = pv.toMap().value(QStringLiteral("items")).toList();
        for (const QVariant& iv : items) {
            const QVariantMap item = iv.toMap();
            const QString id = item.value(QStringLiteral("id")).toString();
            if (id == QStringLiteral("metric-pressure")
                && item.value(QStringLiteral("label")).toString() == QStringLiteral("出口压力(连续旅程)"))
                labelRestored = true;
            if (id != QStringLiteral("labeled-pressure")) continue;
            QStringList sources;
            collectBindingSources(item.value(QStringLiteral("bindingModels")), sources);
            collectBindingSources(item.value(QStringLiteral("bindings")), sources);
            if (sources.contains(QStringLiteral("pressure->") + bindingTarget + QStringLiteral("@data.value")))
                bindingRestored = true;
        }
    }
    vc(labelRestored, "[REOPEN] exact widget label restored via controller projection");
    vc(bindingRestored, "[REOPEN] new pressure binding restored via controller projection");
    vc(callList(&controller, "editingMeasurementConnections").size() == 2,
       "[REOPEN] temporary connection deleted, original two preserved via controller");
    bool tempPointGone = true;
    const QVariantList tags = controller.editingDocument().value(QStringLiteral("project")).toMap()
        .value(QStringLiteral("tags")).toList();
    for (const QVariant& t : tags)
        if (t.toMap().value(QStringLiteral("name")).toString() == QStringLiteral("journey.temp.pressure"))
            tempPointGone = false;
    vc(tempPointGone, "[REOPEN] temporary point removed via controller projection");

    std::printf(failures == 0 ? "CONTINUOUS-JOURNEY REOPEN PASS\n" : "CONTINUOUS-JOURNEY REOPEN FAIL\n");
    return failures == 0 ? 0 : 1;
}
} // namespace

int main(int argc, char** argv)
{
    if (argc >= 6 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--verify-reopen")) {
        const int r = verifyReopen(QString::fromLocal8Bit(argv[2]),
                                   QString::fromLocal8Bit(argv[3]),
                                   QString::fromLocal8Bit(argv[4]),
                                   QString::fromLocal8Bit(argv[5]));
        hyExitTestProcess(r);
    }
    setvbuf(stdout, nullptr, _IONBF, 0);
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    const QString work = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-continuous-journey.hy");
    QFile::remove(work);
    check(QFile::copy(src, work), "[JOURNEY] writable dual-pump canonical copy created");

    int failures = 0;
    QString journeyObjectId, journeyAppId, journeyBindingTarget;
    {
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        ProjectDocumentController controller;
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        if (engine.rootObjects().isEmpty()) { check(false, "production shell loaded"); return 1; }
        auto* root = engine.rootObjects().constFirst();
        auto* window = qobject_cast<QQuickWindow*>(root);
        window->setWidth(1920); window->setHeight(1080); window->show(); window->requestActivate();
        QTest::qWait(250);

        check(QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(work))),
              "[JOURNEY] opened canonical dual-pump project");
        QTest::qWait(500);
        const QVariantList objects = callList(&controller, "editingObjectInstances");
        const QVariantList types = callList(&controller, "editingObjectTypes");
        const QVariantMap type = types.value(0).toMap();
        const QString typeId = type.value(QStringLiteral("id")).toString();
        const QString typeVersion = type.value(QStringLiteral("version")).toString();
        check(objects.size() >= 2 && !typeId.isEmpty(),
              "[JOURNEY] industrial object/type stable identities available");

        const QVariantMap newObject = controller.instantiateEditingObjectDraft(
            typeId, typeVersion, QStringLiteral("连续旅程对象"), QVariantMap(), controller.editingRevision());
        const QString objectId = journeyObjectId = newObject.value(QStringLiteral("id")).toString();
        const QVariantMap newApp = controller.createEditingMonitoringApplicationDraft(
            QStringLiteral("连续旅程应用"), objectId, 2, controller.editingRevision());
        const QString appId = journeyAppId = newApp.value(QStringLiteral("id")).toString();
        check(!objectId.isEmpty() && !appId.isEmpty(),
              "[JOURNEY] new industrial object and monitoring application created via authority");

        check(QMetaObject::invokeMethod(root, "activateObjectTab",
                  Q_ARG(QVariant, QVariant(QStringLiteral("industrialObject"))),
                  Q_ARG(QVariant, QVariant(objectId)),
                  Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))),
                  Q_ARG(QVariant, QVariant(QStringLiteral("连续旅程对象"))),
                  Q_ARG(QVariant, QVariant(QString()))),
              "[JOURNEY] opened industrial object session");
        QTest::qWait(300);
        QQuickItem* addConnectionButton = findVisibleItem(root, QStringLiteral("addMemberConnectionFromObjectButton"));
        check(realClick(window, addConnectionButton),
              "[JOURNEY] real click: add member connection from instance page");
        QTest::qWait(350);
        QObject* entryHost = root->findChild<QObject*>(QStringLiteral("pageHost"));
        QObject* entryDataPage = entryHost ? entryHost->property("item").value<QObject*>() : nullptr;
        QObject* entryEditor = root->findChild<QObject*>(QStringLiteral("memberConnectionEditor"));
        check(entryDataPage
                  && entryDataPage->property("dataSection").toString() == QStringLiteral("connections")
                  && entryEditor
                  && entryEditor->property("selectedObjectId").toString() == objectId
                  && root->property("selectedIndustrialObjectId").toString() == objectId
                  && root->property("selectedObjectId").toString() != objectId,
              "[JOURNEY] add connection entry preselects object without overwriting canvas identity");

        const QVariantMap ds = controller.addEditingDataSource(controller.editingRevision());
        const QString dsId = ds.value(QStringLiteral("id")).toString();
        check(!dsId.isEmpty()
              && controller.updateEditingDataSource(dsId, QStringLiteral("config.host"),
                  QStringLiteral("127.0.0.1"), controller.editingRevision())
              && controller.updateEditingDataSource(dsId, QStringLiteral("enabled"),
                  true, controller.editingRevision()),
              "[JOURNEY] design-time MQTT source created (not connected)");

        check(QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("dataSources")))),
              "[JOURNEY] navigated to data workspace");
        QTest::qWait(300);
        QObject* editor = root->findChild<QObject*>(QStringLiteral("memberConnectionEditor"));
        check(editor != nullptr, "[JOURNEY] member connection editor instantiated in data workspace");
        if (!editor) { failures = g_failures; std::printf("CONTINUOUS-JOURNEY FAIL (%d)\n", failures); return 1; }
        QObject* host = root->findChild<QObject*>(QStringLiteral("pageHost"));
        QObject* dataPage = host ? host->property("item").value<QObject*>() : nullptr;
        check(dataPage != nullptr && dataPage->property("dataSection").isValid(),
              "[JOURNEY] data workspace page root available");
        if (dataPage) dataPage->setProperty("dataSection", QStringLiteral("connections"));
        QTest::qWait(150);
        editor->setProperty("selectedObjectId", objectId);
        editor->setProperty("selectedApplicationId", appId);

        const QVariantList beforeConnsList = callList(&controller, "editingMeasurementConnections");
        const int beforeConns = beforeConnsList.size();
        QQuickItem* createButton = findVisibleItem(root, QStringLiteral("memberEditorCreateButton"));
        check(realClick(window, createButton),
              "[JOURNEY] real click: create member connection");
        QTest::qWait(200);
        const QVariantList measures = editor->property("selectedMeasurementMembers").toList();
        if (!measures.isEmpty())
            editor->setProperty("selectedMeasurementMemberId", measures.first().toMap().value(QStringLiteral("id")));
        QQuickItem* pointField = findVisibleByPlaceholder(root, QStringLiteral("新点位名称"));
        typeInto(window, pointField, QStringLiteral("journey.temp.pressure"));
        check(realClick(window, findVisibleItem(root, QStringLiteral("commitMeasurementConnectionButton"))),
              "[JOURNEY] real click: commit new design point/connection");
        QTest::qWait(200);
        const QVariantList afterCreate = callList(&controller, "editingMeasurementConnections");
        QString newConnId;
        for (const QVariant& c : afterCreate) {
            const QString cid = c.toMap().value(QStringLiteral("id")).toString();
            if (findById(beforeConnsList, cid).isEmpty()) { newConnId = cid; break; }
        }
        check(afterCreate.size() == beforeConns + 1 && !newConnId.isEmpty(),
              "[JOURNEY] new connection created with stable connectionId");

        QVariant rowsVar;
        QMetaObject::invokeMethod(editor, "connectionRows", Qt::DirectConnection, Q_RETURN_ARG(QVariant, rowsVar));
        QVariantMap targetRow;
        for (const QVariant& r : rowsVar.toList())
            if (r.toMap().value(QStringLiteral("id")).toString() == newConnId) targetRow = r.toMap();
        check(!targetRow.isEmpty() && QMetaObject::invokeMethod(editor, "openConnectionEdit",
                  Q_ARG(QVariant, QVariant(targetRow))),
              "[JOURNEY] opened authoritative MQTT source dialog for new connection");
        QQuickItem* pathField = findVisibleItem(root, QStringLiteral("connectionTagPathField"));
        typeInto(window, pathField, QStringLiteral("journey.outlet_pressure"));
        QVariantMap emptyCtx;
        check(QMetaObject::invokeMethod(root, "navigateTo",
                  Q_ARG(QVariant, QVariant(QStringLiteral("tags"))),
                  Q_ARG(QVariant, QVariant::fromValue(emptyCtx))),
              "[JOURNEY] left data workspace with connection config open");
        QTest::qWait(300);
        QVariantMap locateConn;
        locateConn.insert(QStringLiteral("objectId"), newConnId);
        locateConn.insert(QStringLiteral("parentId"), objectId);
        check(QMetaObject::invokeMethod(root, "navigateTo",
                  Q_ARG(QVariant, QVariant(QStringLiteral("data.connection.locate"))),
                  Q_ARG(QVariant, QVariant::fromValue(locateConn))),
              "[JOURNEY] returned to the same connection");
        QTest::qWait(400);
        editor = root->findChild<QObject*>(QStringLiteral("memberConnectionEditor"));
        QQuickItem* restoredPath = findVisibleItem(root, QStringLiteral("connectionTagPathField"));
        check(editor && restoredPath
                  && restoredPath->property("text").toString() == QStringLiteral("journey.outlet_pressure"),
              "[JOURNEY] uncommitted connection config survives page switch");
        QQuickItem* sourceCombo = findVisibleItem(root, QStringLiteral("connectionSourceCombo"));
        if (sourceCombo) {
            sourceCombo->forceActiveFocus();
            QTest::keyClick(window, Qt::Key_Down);
            QTest::qWait(60);
            QTest::keyClick(window, Qt::Key_Return);
            QTest::qWait(80);
        }
        check(realClick(window, findVisibleItem(root, QStringLiteral("commitConnectionEditButton"))),
              "[JOURNEY] real click: commit MQTT source/path configuration");
        QTest::qWait(150);
        const QVariantMap configured = findById(callList(&controller, "editingMeasurementConnections"), newConnId);
        check(configured.value(QStringLiteral("source")).toMap().value(QStringLiteral("tagPath")).toString()
                  == QStringLiteral("journey.outlet_pressure")
              && configured.value(QStringLiteral("resolution")).toString() == QStringLiteral("Unresolved"),
              "[JOURNEY] configured endpoint stays design-time Unresolved");

        QMetaObject::invokeMethod(editor, "connectionRows", Qt::DirectConnection, Q_RETURN_ARG(QVariant, rowsVar));
        for (const QVariant& r : rowsVar.toList())
            if (r.toMap().value(QStringLiteral("id")).toString() == newConnId) targetRow = r.toMap();
        QVariant deletedKey;
        QMetaObject::invokeMethod(root, "objectTabKey", Q_RETURN_ARG(QVariant, deletedKey),
            Q_ARG(QVariant, QVariant(QStringLiteral("connection"))),
            Q_ARG(QVariant, QVariant(newConnId)),
            Q_ARG(QVariant, QVariant(QStringLiteral("dataSources"))),
            Q_ARG(QVariant, QVariant(objectId)));
        check(root->property("activeSessionKey").toString() == deletedKey.toString(),
              "[JOURNEY] connection being deleted is the active editor session");
        check(!targetRow.isEmpty() && QMetaObject::invokeMethod(editor, "openConnectionRemove",
                  Q_ARG(QVariant, QVariant(targetRow))),
              "[JOURNEY] opened authoritative remove dialog");
        check(realClick(window, findVisibleItem(root, QStringLiteral("commitConnectionRemoveButton"))),
              "[JOURNEY] real click: remove temporary connection");
        QTest::qWait(180);
        check(callList(&controller, "editingMeasurementConnections").size() == beforeConns,
              "[JOURNEY] temporary connection removed; original two preserved");
        bool staleTab = false;
        for (const QVariant& t : root->property("objectTabs").toList())
            if (t.toMap().value(QStringLiteral("key")).toString() == deletedKey.toString()) staleTab = true;
        check(!staleTab && root->property("activeSessionKey").toString() != deletedKey.toString()
                  && root->property("duplicateEditorSessionCount").toInt() == 0,
              "[JOURNEY] deleting connection closes its tab and leaves a valid successor");

        check(QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas")))),
              "[JOURNEY] navigated to canvas workspace");
        QTest::qWait(500);
        QObject* canvas = root->findChild<QObject*>(QStringLiteral("pageHost"));
        canvas = canvas ? canvas->property("item").value<QObject*>() : nullptr;
        check(canvas != nullptr, "[JOURNEY] canvas instantiated");
        check(QMetaObject::invokeMethod(root, "selectWidgetById",
                  Q_ARG(QVariant, QVariant(QStringLiteral("metric-pressure")))),
              "[JOURNEY] selected real widget by stable id");
        QTest::qWait(120);
        QQuickItem* labelField = findVisibleItem(root, QStringLiteral("inspLabel"));
        typeInto(window, labelField, QStringLiteral("出口压力(连续旅程)"));
        bool labelOk = false;
        for (const QVariant& w : canvas->property("canvasWidgets").toList())
            if (w.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")
                    && w.toMap().value(QStringLiteral("label")).toString() == QStringLiteral("出口压力(连续旅程)"))
                labelOk = true;
        check(labelOk, "[JOURNEY] real keyboard edit changed canvas property");

        // 普通点位绑定编辑使用没有成员来源的独立图元，不能破坏已修正样例的唯一来源。
        check(QMetaObject::invokeMethod(root, "selectWidgetById",
                  Q_ARG(QVariant, QVariant(QStringLiteral("labeled-pressure"))))
              && root->property("selectedObjectId").toString() == QStringLiteral("labeled-pressure"),
              "[JOURNEY] selected independent ordinary-tag widget by stable id");
        root->setProperty("activeInspectorTab", QVariant(QStringLiteral("binding")));
        QTest::qWait(120);
        QObject* panel = root->findChild<QObject*>(QStringLiteral("bindingActionsPanel"));
        const QVariantList bindProps = panel ? panel->property("bindingPropertyOptions").toList() : QVariantList();
        const QString bindProp = journeyBindingTarget = QStringLiteral("value");
        check(bindProps.contains(bindProp), "[JOURNEY] labeled-pressure exposes its real bindable value property");
        if (panel) {
            panel->setProperty("bindingProperty", bindProp);
            QMetaObject::invokeMethod(panel, "bindingPropertyChangedByUser", Q_ARG(QString, bindProp));
            panel->setProperty("bindingTag", QStringLiteral("pressure"));
            QMetaObject::invokeMethod(panel, "bindingTagChangedByUser", Q_ARG(QString, QStringLiteral("pressure")));
        }
        typeInto(window, findVisibleItem(panel, QStringLiteral("bindingSourcePathField")), QStringLiteral("data.value"));
        check(realClick(window, findVisibleItem(root, QStringLiteral("applyBindingButton"))),
              "[JOURNEY] real click: add binding to selected widget");
        const QString sel = root->property("selectedObjectId").toString();
        bool bindOk = false;
        for (const QVariant& b : root->property("objectBindings").toMap().value(sel).toList())
            if (b.toMap().value(QStringLiteral("sourceRef")).toString() == QStringLiteral("pressure")
                    && b.toMap().value(QStringLiteral("targetProperty")).toString() == bindProp
                    && b.toMap().value(QStringLiteral("sourcePath")).toString() == QStringLiteral("data.value")) bindOk = true;
        check(bindOk, "[JOURNEY] binding entered shared object identity");
        // [FIXTURE] 以真实绑定投影制造悬空点位；校验器仍从当前工程事实生成错误。
        const QVariantMap cleanBindings = root->property("objectBindings").toMap();
        QVariantMap staleBindings = cleanBindings;
        QVariantList staleList = staleBindings.value(sel).toList();
        QVariantMap stale;
        stale.insert(QStringLiteral("sourceRef"), QStringLiteral("journey.removed.tag"));
        stale.insert(QStringLiteral("targetProperty"), bindProp);
        staleList.append(stale);
        staleBindings.insert(sel, staleList);
        root->setProperty("objectBindings", staleBindings);
        check(realClick(window, findVisibleItem(root, QStringLiteral("topbar-validate")))
              && root->property("validationRan").toBool(),
              "[JOURNEY] real click: run validation on stale binding fixture");
        QVariantMap realIssue;
        for (const QVariant& e : root->property("validationErrors").toList())
            if (e.toMap().value(QStringLiteral("sourceRef")).toString() == QStringLiteral("journey.removed.tag")
                    && e.toMap().value(QStringLiteral("objectId")).toString() == sel) realIssue = e.toMap();
        check(!realIssue.isEmpty(), "[JOURNEY] C++ validator produced real object-scoped error");
        // 当前语义：带 pageId+objectId 的问题直接回到所属画面并选中对象（binding 检查器），
        // 不再跳到独立 bindings 页；断言同时检查页面与选中对象，强于旧的单页断言。
        check(QMetaObject::invokeMethod(root, "jumpToIssue", Q_ARG(QVariant, QVariant(realIssue)))
              && root->property("activePageId").toString() == QStringLiteral("canvas")
              && root->property("selectedObjectId").toString() == sel,
              "[JOURNEY] validation issue navigated back to owning object on canvas");
        root->setProperty("objectBindings", cleanBindings);
        QMetaObject::invokeMethod(root, "runValidation");
        QTest::qWait(120);
        bool staleCleared = true;
        for (const QVariant& e : root->property("validationErrors").toList())
            if (e.toMap().value(QStringLiteral("sourceRef")).toString() == QStringLiteral("journey.removed.tag"))
                staleCleared = false;
        check(staleCleared, "[JOURNEY] stale binding removed after locate");

        // 真实用户保存已打开工程：目标文件存在，走 canonical 基线保型覆盖路径。
        check(realClick(window, findVisibleItem(root, QStringLiteral("topbar-save"))),
              "[JOURNEY] real click: save project");
        QTest::qWait(400);
        check(QFile::exists(work) && !root->property("projectDirty").toBool(),
              "[JOURNEY] save wrote .hy and cleared dirty state");
    } // 首个引擎/控制器销毁 = 完整退出

    QProcess child;
    child.setProgram(QCoreApplication::applicationFilePath());
    child.setArguments({QStringLiteral("--verify-reopen"), work,
                        journeyObjectId, journeyAppId, journeyBindingTarget});
    child.start();
    const bool finished = child.waitForFinished(30000);
    std::printf("%s", child.readAllStandardOutput().constData());
    if (!child.readAllStandardError().isEmpty())
        std::fprintf(stderr, "%s", child.readAllStandardError().constData());
    check(finished && child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0,
          "[JOURNEY] independent process reopened saved project");
    failures = g_failures + (finished && child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0 ? 0 : 1);
    std::printf(failures == 0 ? "CONTINUOUS-JOURNEY PASS\n" : "CONTINUOUS-JOURNEY FAIL (%d)\n", failures);
    fflush(stdout); fflush(stderr);
    hyExitTestProcess(failures == 0 ? 0 : 1);
}
