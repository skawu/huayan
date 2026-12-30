// S3 真实 GUI 证据：隔离 Qt 窗口中点击「复用同型对象」，保存→独立 Controller 重开。
// 工程模型由 Controller 夹具构造；复用动作、保存与读回必须由真实控件/权威链完成。
#include "engineering_helpers.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QUuid>
#include <QGuiApplication>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QPointF>
#include <QPointer>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>
#include <QTemporaryDir>
#include <QVariantList>
#include <QVariantMap>
#include <cstdio>

#include "projectdocumentcontroller.h"
#include "hydesignerappearance.h"
#include <QClipboard>

namespace {
QQuickItem* visibleItem(QQuickItem* root, const QString& name)
{
    if (!root || !root->isVisible()) return nullptr;
    if (root->objectName() == name && root->width() > 1 && root->height() > 1) return root;
    for (auto* child : root->childItems()) {
        if (auto* found = visibleItem(child, name)) return found;
    }
    return nullptr;
}
bool clickItem(QQuickWindow* window, QQuickItem* item)
{
    if (!window || !item || !item->isVisible()) return false;
    const QPointF p = item->mapToItem(window->contentItem(),
        QPointF(item->width() / 2, item->height() / 2));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, p.toPoint());
    QTest::qWait(220);
    return true;
}
int typeText(QQuickWindow* window, QQuickItem* item, const QString& text)
{
    if (!window || !item) return 0;
    QMetaObject::invokeMethod(item, "forceActiveFocus");
    QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier, 20);
    int typed = 0;
    for (const QChar ch : text) {
        Qt::Key key = Qt::Key_unknown;
        if (ch.isDigit()) key = static_cast<Qt::Key>(Qt::Key_0 + ch.digitValue());
        else if (ch == QLatin1Char('.')) key = Qt::Key_Period;
        else if (ch >= QLatin1Char('a') && ch <= QLatin1Char('z'))
            key = static_cast<Qt::Key>(Qt::Key_A + (ch.unicode() - QLatin1Char('a').unicode()));
        else if (ch >= QLatin1Char('A') && ch <= QLatin1Char('Z'))
            key = static_cast<Qt::Key>(Qt::Key_A + (ch.unicode() - QLatin1Char('A').unicode()));
        if (key == Qt::Key_unknown) continue;
        Q_UNUSED(key)
        QTest::keyEvent(QTest::Click, window, ch.toLatin1(), Qt::NoModifier, 20);
        ++typed;
    }
    return typed;
}
QObject* modelPage(QQuickWindow* window)
{
    auto* host = window->findChild<QObject*>(QStringLiteral("pageHost"));
    return host ? host->property("item").value<QObject*>() : nullptr;
}
QString contextField(QQuickWindow* window, const QString& label)
{
    const auto context = window->property("contextSelection").toMap();
    for (const auto& field : context.value(QStringLiteral("fields")).toList()) {
        const auto map = field.toMap();
        if (map.value(QStringLiteral("label")).toString() == label)
            return map.value(QStringLiteral("value")).toString();
    }
    return {};
}
QString instanceSessionKey(QQuickWindow* window, const QString& kind, const QString& id)
{
    QVariant key;
    QMetaObject::invokeMethod(window, "objectTabKey", Q_RETURN_ARG(QVariant, key),
        Q_ARG(QVariant, QVariant(kind)), Q_ARG(QVariant, QVariant(id)),
        Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))), Q_ARG(QVariant, QVariant(QString())));
    return key.toString();
}
bool activeInstanceSession(QQuickWindow* window, const QString& kind, const QString& id, const QString& title)
{
    const QString key = instanceSessionKey(window, kind, id);
    const QVariantMap project = window->property("currentProject").toMap();
    const QVariantMap typed = window->property("typedSelection").toMap();
    const QVariantMap active = window->property("activeEditorSession").toMap();
    auto* tab = visibleItem(window->contentItem(), QStringLiteral("editorTabTitle-") + key);
    return !key.isEmpty() && window->property("activeSessionKey").toString() == key
        && typed.value(QStringLiteral("projectId")) == project.value(QStringLiteral("projectId"))
        && typed.value(QStringLiteral("resourceKind")).toString() == kind
        && typed.value(QStringLiteral("resourceId")).toString() == id
        && active.value(QStringLiteral("objectId")).toString() == id
        && active.value(QStringLiteral("title")).toString() == title
        && tab && tab->parentItem() && tab->parentItem()->property("isActiveTab").toBool();
}
bool selectPickerIndex(QQuickWindow* window, QQuickItem* picker, int index)
{
    if (!picker || index < 0 || index >= picker->property("count").toInt()
        || !clickItem(window, picker)) return false;
    QTest::keyClick(window, Qt::Key_Home, Qt::NoModifier, 30);
    for (int i = 0; i < index; ++i)
        QTest::keyClick(window, Qt::Key_Down, Qt::NoModifier, 30);
    QTest::keyClick(window, Qt::Key_Return, Qt::NoModifier, 30);
    QTest::qWait(250);
    return picker->property("currentIndex").toInt() == index;
}
void captureInstanceEvidence(QQuickWindow* window, const QString& filename)
{
    const QByteArray evidenceDir = qgetenv("HUAYAN_MODEL_REUSE_EVIDENCE_DIR");
    if (evidenceDir.isEmpty()) return;
    const QString dir = QString::fromLocal8Bit(evidenceDir);
    const auto image = window->grabWindow();
    eng::check(!image.isNull() && QDir().mkpath(dir)
        && image.save(dir + QLatin1Char('/') + filename, "PNG"),
        "Bug25 actual model instance window evidence captured");
}
QString idOf(const QVariantMap& m) { return m.value(QStringLiteral("id")).toString(); }
QVariantMap findById(const QVariantList& list, const QString& id)
{
    for (const QVariant& v : list)
        if (idOf(v.toMap()) == id) return v.toMap();
    return {};
}
} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("s3-reuse-gui.hy"));
    QString sourceId, memberId, feedbackId, appId, roleId, sourceConnectionId, pageIdForReuse;
    int revision = 0;

    {
        ProjectDocumentController c;
        const QVariantMap project = c.createProject(QStringLiteral("S3 复用工程"),
            QStringLiteral("隔离 GUI 复用夹具"), QStringLiteral("designer"));
        const QVariantMap seed{
            {QStringLiteral("project"), QVariantMap{
                {QStringLiteral("projectId"), idOf(project)},
                {QStringLiteral("name"), QStringLiteral("S3 复用工程")},
                {QStringLiteral("status"), QStringLiteral("Draft")},
                {QStringLiteral("entryPageId"), QStringLiteral("page-1")},
                {QStringLiteral("pages"), QVariantList{
                    QVariantMap{{QStringLiteral("id"), QStringLiteral("page-1")},
                        {QStringLiteral("title"), QStringLiteral("画面 1")},
                        {QStringLiteral("width"), 1920}, {QStringLiteral("height"), 1080},
                        {QStringLiteral("items"), QVariantList{}}}}}}}
        };
        if (!c.beginEditing(seed)) { eng::check(false, "fixture editing authority"); return 1; }
        const QVariantMap type = c.createEditingObjectTypeDraft(
            QVariantMap{{QStringLiteral("name"), QStringLiteral("调节阀")},
                {QStringLiteral("members"), QVariantList{
                    QVariantMap{{QStringLiteral("name"), QStringLiteral("开度")},
                        {QStringLiteral("category"), QStringLiteral("configuration")},
                        {QStringLiteral("valueType"), QStringLiteral("number")},
                        {QStringLiteral("configurable"), true}, {QStringLiteral("unit"), QStringLiteral("%")}},
                    QVariantMap{{QStringLiteral("name"), QStringLiteral("阀位反馈")},
                        {QStringLiteral("category"), QStringLiteral("measurement")},
                        {QStringLiteral("valueType"), QStringLiteral("number")},
                        {QStringLiteral("configurable"), false}, {QStringLiteral("unit"), QStringLiteral("%")}}}}},
            c.editingRevision());
        const QVariantList members = type.value(QStringLiteral("members")).toList();
        for (const QVariant& v : members) {
            const QVariantMap m = v.toMap();
            if (m.value(QStringLiteral("name")).toString() == QStringLiteral("开度"))
                memberId = idOf(m);
            if (m.value(QStringLiteral("name")).toString() == QStringLiteral("阀位反馈"))
                feedbackId = idOf(m);
        }
        const QVariantMap instance = c.instantiateEditingObjectDraft(
            idOf(type), QStringLiteral("1.0.0"), QStringLiteral("调节阀 A"),
            QVariantMap{{memberId, QVariant(42.5)}}, c.editingRevision());
        sourceId = idOf(instance);
        const QVariantMap def = c.createEditingApplicationDefinitionDraft(
            QVariantMap{{QStringLiteral("name"), QStringLiteral("流体应用")},
                {QStringLiteral("roles"), QVariantList{
                    QVariantMap{{QStringLiteral("id"), QStringLiteral("valve-role")},
                        {QStringLiteral("name"), QStringLiteral("调节角色")},
                        {QStringLiteral("typeRef"), QVariantMap{{QStringLiteral("id"), idOf(type)},
                            {QStringLiteral("version"), QStringLiteral("1.0.0")}}},
                        {QStringLiteral("min"), 1}, {QStringLiteral("max"), 4}}}}},
            c.editingRevision());
        const QVariantList roles = def.value(QStringLiteral("roles")).toList();
        roleId = idOf(roles.isEmpty() ? QVariantMap() : roles.first().toMap());
        const QVariantMap appInst = c.instantiateEditingApplicationDraft(
            idOf(def), def.value(QStringLiteral("version")).toString(),
            QStringLiteral("流体应用 01"), c.editingRevision());
        appId = idOf(appInst);
        c.assignEditingObjectToApplicationRole(appId, roleId, sourceId, c.editingRevision());
        const QVariantMap connection = c.createEditingMeasurementConnectionDraft(
            appId, sourceId, feedbackId, QStringLiteral("阀位反馈"), c.editingRevision());
        sourceConnectionId = idOf(connection);
        const QVariantMap page = c.addEditingPage(QStringLiteral("工艺画面"), c.editingRevision());
        pageIdForReuse = idOf(page);
        QVariantList items;
        items.append(QVariantMap{
            {QStringLiteral("id"), QStringLiteral("valve-widget")},
            {QStringLiteral("assetId"), QStringLiteral("component.industrial.valve")},
            {QStringLiteral("type"), QStringLiteral("IndustrialValve")},
            {QStringLiteral("label"), QStringLiteral("调节阀 A")},
            {QStringLiteral("x"), 120}, {QStringLiteral("y"), 120},
            {QStringLiteral("width"), 160}, {QStringLiteral("height"), 120},
            {QStringLiteral("objectRef"), sourceId}});
        items.append(QVariantMap{
            {QStringLiteral("id"), QStringLiteral("valve-reading")},
            {QStringLiteral("assetId"), QStringLiteral("component.industrial.metric-card")},
            {QStringLiteral("type"), QStringLiteral("IndustrialMetricCard")},
            {QStringLiteral("label"), QStringLiteral("阀位反馈")},
            {QStringLiteral("x"), 420}, {QStringLiteral("y"), 120},
            {QStringLiteral("width"), 240}, {QStringLiteral("height"), 120},
            {QStringLiteral("objectRef"), sourceId}});
        c.syncEditingPageItems(idOf(page), items, c.editingRevision());
        const QVariantMap ref = c.attachEditingMemberToWidgetDraft(idOf(page),
            QStringLiteral("valve-reading"), QStringLiteral("value"),
            sourceConnectionId, c.editingRevision());
        eng::check(!sourceConnectionId.isEmpty() && !idOf(ref).isEmpty(),
            "S3 GUI fixture has a real member connection and presentation reference");
        eng::check(c.saveEditingProject(path), "S3 GUI fixture saved");
    }

    // First-save from a populated engineering seed: the new target has no
    // disk predecessor, even though the editing baseline contains instances.
    // A parameter edit must not discard definitions, application assignments,
    // member connections or the source file.
    {
        ProjectDocumentController seeded;
        QVariantMap seed = seeded.openProjectCanonical(path);
        if (seed.isEmpty()) {
            eng::check(false, "source seed opens through canonical authority");
            return 1;
        }
        QVariantMap project = seed.value(QStringLiteral("project")).toMap();
        project.remove(QStringLiteral("projectId"));
        project.insert(QStringLiteral("name"), QStringLiteral("S3 seeded first save"));
        seed.insert(QStringLiteral("project"), project);
        if (!seeded.beginEditing(seed)) {
            eng::check(false, "seeded first save has a populated editing authority");
            return 1;
        }
        const QVariantMap changed = seeded.updateEditingObjectInstanceDraft(
            sourceId, QVariantMap{{memberId, QVariant(47.5)}}, seeded.editingRevision());
        eng::check(!changed.isEmpty(), "seeded first save changes a real model parameter");
        const QString seededPath = dir.filePath(QStringLiteral("s3-seeded-first-save.hy"));
        eng::check(seeded.saveEditingProject(seededPath), "populated edited seed saves to a new target");
        ProjectDocumentController reopened;
        const QVariantMap loaded = reopened.openProjectCanonical(seededPath);
        eng::check(!loaded.isEmpty() && reopened.beginEditing(loaded), "populated seed reopens");
        const QVariantMap instance = findById(reopened.editingObjectInstances(), sourceId);
        eng::check(instance.value(QStringLiteral("parameterValues")).toMap().value(memberId).toDouble() == 47.5,
            "seeded parameter preserved after reopening");
        eng::check(reopened.editingObjectTypes().size() == 1 &&
                   reopened.editingApplicationDefinitions().size() == 1 &&
                   reopened.editingApplicationInstances().size() == 1,
            "seeded model and application siblings retained");
        const QVariantMap loadedCanonicalContent = loaded.value(QStringLiteral("canonicalContent")).toMap();
        const QVariantMap originalSlots = seed.value(QStringLiteral("canonicalContent")).toMap();
        const QJsonDocument data = QJsonDocument::fromJson(loadedCanonicalContent.value(QStringLiteral("data")).toString().toUtf8());
        const QJsonDocument originalData = QJsonDocument::fromJson(originalSlots.value(QStringLiteral("data")).toString().toUtf8());
        eng::check(data.isObject() && originalData.isObject() && data.object() == originalData.object() &&
                   data.object().value(QStringLiteral("objectMemberConnections")).toArray().size() == 1,
            "unmodified member connection and data slot retained");
        const QVariantMap oldDoc = reopened.openProjectCanonical(path);
        eng::check(!oldDoc.isEmpty() && reopened.beginEditing(oldDoc), "original project still opens");
        eng::check(findById(reopened.editingObjectInstances(), sourceId).value(QStringLiteral("parameterValues"))
                       .toMap().value(memberId).toDouble() == 42.5,
            "first save never changes source project parameter");
    }

    ProjectDocumentController controller;
    HyDesignerAppearance appearance(app);
    appearance.setDesired(QStringLiteral("Light"));
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("designerAppearance"), &appearance);
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { eng::check(false, "production shell loaded"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    eng::openAndLoad(window, path);

    // Bug25: enter the actual instance workbench without navigating to a
    // preselected object. A nonempty model must offer a discoverable choice,
    // yet no parameter action or global connection count may imply selection.
    QMetaObject::invokeMethod(window, "activatePage",
        Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))));
    QTest::qWait(450);
    auto* initialRow = visibleItem(window->contentItem(), QStringLiteral("openObjectWorkspace-") + sourceId);
    auto* initialState = visibleItem(window->contentItem(), QStringLiteral("instanceSelectionState"));
    eng::check(initialRow && initialRow->isEnabled()
        && !visibleItem(window->contentItem(), QStringLiteral("updateInstanceParametersButton"))
        && initialState && initialState->property("text").toString().contains(QStringLiteral("尚未选择"))
        && modelPage(window) && modelPage(window)->property("selectedObjectId").toString().isEmpty()
        && contextField(window, QStringLiteral("采集连接")).isEmpty(),
        "Bug25 nonempty instance collection has explicit unselected prompt and no edit context/action");
    captureInstanceEvidence(window, QStringLiteral("instance-picker-unselected.png"));
    eng::check(clickItem(window, initialRow)
        && modelPage(window) && modelPage(window)->property("selectedObjectId").toString() == sourceId
        && contextField(window, QStringLiteral("工业对象")) == QStringLiteral("调节阀 A")
        && activeInstanceSession(window, QStringLiteral("industrialObject"), sourceId, QStringLiteral("调节阀 A"))
        && contextField(window, QStringLiteral("采集连接")).startsWith(QStringLiteral("1 条")),
        "Bug25 actual collection opens unique object and its own connection only");
    captureInstanceEvidence(window, QStringLiteral("instance-picker-selected.png"));

    QMetaObject::invokeMethod(window, "activateObjectTab",
        Q_ARG(QVariant, QVariant(QStringLiteral("industrialObject"))),
        Q_ARG(QVariant, QVariant(sourceId)),
        Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("调节阀 A"))),
        Q_ARG(QVariant, QVariant(QString())));
    QTest::qWait(500);

    auto* reuseButton = visibleItem(window->contentItem(), QStringLiteral("reuseSameTypeObjectButton"));
    eng::check(reuseButton && reuseButton->isEnabled(),
        "S3 reuse button is visible and enabled for the selected object");
    if (!reuseButton || !reuseButton->isEnabled()) return 1;

    // 可比操作：先在真实控件上手工创建同类对象并录入独立参数。
    int manualActions = 0;
    QString manualId;
    QElapsedTimer manualTimer;
    manualTimer.start();
    auto* createDraftButton = visibleItem(window->contentItem(),
        QStringLiteral("createInstanceDraftButton"));
    if (createDraftButton && clickItem(window, createDraftButton)) {
        ++manualActions;
        auto* typeCombo = visibleItem(window->contentItem(),
            QStringLiteral("createTypeCombo"));
        if (typeCombo && clickItem(window, typeCombo)) {
            ++manualActions;
            QTest::keyClick(window, Qt::Key_Down, Qt::NoModifier, 20);
            QTest::keyClick(window, Qt::Key_Enter, Qt::NoModifier, 20);
            manualActions += 2;
            QTest::qWait(200);
        }
        auto* manualName = visibleItem(window->contentItem(),
            QStringLiteral("newObjectNameField"));
        auto* manualParam = visibleItem(window->contentItem(),
            QStringLiteral("createParameter-") + memberId);
        manualActions += typeText(window, manualName, QStringLiteral("manual"));
        manualActions += typeText(window, manualParam, QStringLiteral("88.5"));
        auto* confirmManual = visibleItem(window->contentItem(),
            QStringLiteral("confirmCreateInstanceButton"));
        if (confirmManual && clickItem(window, confirmManual)) ++manualActions;
    }
    const QVariantList afterManual = controller.editingObjectInstances();
    for (const QVariant& v : afterManual) {
        const QVariantMap o = v.toMap();
        if (o.value(QStringLiteral("name")).toString() == QStringLiteral("manual"))
            manualId = idOf(o);
    }
    eng::check(!manualId.isEmpty()
            && findById(afterManual, manualId).value(QStringLiteral("parameterValues"))
                .toMap().value(memberId).toDouble() == 88.5,
        "manual GUI path creates one independent object with the typed parameter");
    QTest::qWait(120);
    eng::check(!manualId.isEmpty() && activeInstanceSession(window, QStringLiteral("industrialObject"), manualId,
        QStringLiteral("manual")) && contextField(window, QStringLiteral("工业对象")) == QStringLiteral("manual"),
        "Bug25 created instance opens its own active tab and context");
    // 手工路径的角色/连接入口必须在应用工作区可见，才可能继续构成同等完整任务。
    auto* applicationsSection = visibleItem(window->contentItem(),
        QStringLiteral("modelSection-applications"));
    if (applicationsSection && clickItem(window, applicationsSection)) ++manualActions;
    QTest::qWait(200);
    eng::check(visibleItem(window->contentItem(), QStringLiteral("applicationInstancePicker"))
            && visibleItem(window->contentItem(), QStringLiteral("applicationObjectPicker"))
            && visibleItem(window->contentItem(), QStringLiteral("applicationRolePicker"))
            && visibleItem(window->contentItem(), QStringLiteral("assignObjectToApplicationButton"))
            && visibleItem(window->contentItem(), QStringLiteral("addMemberConnectionButton")),
        "manual path exposes real application, object, role and connection controls");
    eng::check(window->property("activeSessionKey").toString() == QStringLiteral("page|modelInstances")
        && window->property("typedSelection").toMap().isEmpty(),
        "Bug25 switching instance section uses collection tab without old object highlight");
    const QVariantList apps = controller.editingApplicationInstances();
    int appIndex = -1, roleObjectIndex = -1;
    for (int i = 0; i < apps.size(); ++i) if (idOf(apps.at(i).toMap()) == appId) appIndex = i;
    for (int i = 0; i < afterManual.size(); ++i) if (idOf(afterManual.at(i).toMap()) == manualId) roleObjectIndex = i;
    auto* appPicker = visibleItem(window->contentItem(), QStringLiteral("applicationInstancePicker"));
    const QString appName = findById(apps, appId).value(QStringLiteral("name")).toString();
    eng::check(selectPickerIndex(window, appPicker, appIndex)
        && activeInstanceSession(window, QStringLiteral("industrialApp"), appId, appName),
        "Bug25 application selection activates the application session");
    auto* appObjectPicker = visibleItem(window->contentItem(), QStringLiteral("applicationObjectPicker"));
    eng::check(selectPickerIndex(window, appObjectPicker, roleObjectIndex)
        && activeInstanceSession(window, QStringLiteral("industrialApp"), appId, appName)
        && contextField(window, QStringLiteral("应用身份")) == appId
        && modelPage(window) && modelPage(window)->property("selectedObjectId").toString() == manualId,
        "Bug25 role object picker preserves the application tab and its context");
    auto* manualHost = window->findChild<QObject*>(QStringLiteral("pageHost"));
    QObject* manualPage = manualHost ? manualHost->property("item").value<QObject*>() : nullptr;
    if (manualPage) manualPage->setProperty("selectedRoleId", roleId);
    auto* assignButton = visibleItem(window->contentItem(),
        QStringLiteral("assignObjectToApplicationButton"));
    if (assignButton && clickItem(window, assignButton)) ++manualActions;
    QTest::qWait(250);
    bool manualRoleAssigned = false;
    for (const QVariant& av : controller.editingApplicationInstances()) {
        for (const QVariant& r : av.toMap().value(QStringLiteral("roleAssignments")).toList()) {
            if (r.toMap().value(QStringLiteral("objectInstanceId")).toString() == manualId)
                manualRoleAssigned = true;
        }
    }
    eng::check(manualRoleAssigned,
        "manual GUI path assigns the new object to the same application role");
    QMetaObject::invokeMethod(window, "activatePage",
        Q_ARG(QVariant, QVariant(QStringLiteral("dataSources"))));
    QTest::qWait(300);
    auto* dataHost = window->findChild<QObject*>(QStringLiteral("pageHost"));
    QObject* dataPage = dataHost ? dataHost->property("item").value<QObject*>() : nullptr;
    QObject* connectionEditor = dataPage
        ? dataPage->findChild<QObject*>(QStringLiteral("memberConnectionEditor")) : nullptr;
    eng::check(connectionEditor && connectionEditor->property("canEdit").toBool(),
        "manual path reaches the editable member connection editor");
    if (connectionEditor) {
        connectionEditor->setProperty("selectedApplicationId", appId);
        connectionEditor->setProperty("selectedObjectId", manualId);
        QMetaObject::invokeMethod(connectionEditor, "openMeasurementDialog");
        connectionEditor->setProperty("selectedMeasurementMemberId", feedbackId);
        connectionEditor->setProperty("newMeasurementPointName", QStringLiteral("valveBfeedback"));
        QMetaObject::invokeMethod(connectionEditor, "createMeasurementConnection");
        manualActions += 4;
        QTest::qWait(300);
    }
    bool manualConnectionCreated = false;
    for (const QVariant& c : controller.editingMeasurementConnections()) {
        const QVariantMap cm = c.toMap();
        if (cm.value(QStringLiteral("target")).toMap()
                .value(QStringLiteral("objectInstanceId")).toString() == manualId)
            manualConnectionCreated = true;
    }
    eng::check(manualConnectionCreated,
        "manual GUI path creates an independent member connection for the new object");

    // 手工路径必须达到与复用路径同等的完整结果：同一工程页上的设备/读数图元 +
    // 指向本对象独立测量连接的设计期成员引用。图元经画布真实 insertCanvasComponent
    // 落位，成员引用经 Shell.linkSelectedWidgetToMemberConnection 建立，不用私有替身。
    QString manualConnectionId;
    for (const QVariant& c : controller.editingMeasurementConnections()) {
        const QVariantMap cm = c.toMap();
        if (cm.value(QStringLiteral("target")).toMap()
                .value(QStringLiteral("objectInstanceId")).toString() == manualId)
            manualConnectionId = idOf(cm);
    }
    window->setProperty("pendingCanvasPageId", pageIdForReuse);
    QMetaObject::invokeMethod(window, "activatePage",
        Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
    QTest::qWait(400);
    auto* canvasHost = window->findChild<QObject*>(QStringLiteral("pageHost"));
    QObject* canvasPage = canvasHost ? canvasHost->property("item").value<QObject*>() : nullptr;
    eng::check(canvasPage != nullptr, "manual path reaches the real canvas editor");
    if (canvasPage) {
        const QVariantMap valveInfo{
            {QStringLiteral("id"), QStringLiteral("component.industrial.valve")},
            {QStringLiteral("assetId"), QStringLiteral("component.industrial.valve")},
            {QStringLiteral("type"), QStringLiteral("IndustrialValve")},
            {QStringLiteral("label"), QStringLiteral("调节阀 B")},
            {QStringLiteral("designerEntryUri"), QStringLiteral("qrc:/huayan/designer/components/HyIndustrialValvePreview.qml")},
            {QStringLiteral("sourceVersion"), QStringLiteral("0.1.0")},
            {QStringLiteral("fromAssetCatalog"), true},
            {QStringLiteral("objectRef"), manualId}};
        // The production asset tray supplies the complete installed catalog
        // identity. Do not synthesize a versionless/URI-incomplete asset whose
        // binding contract cannot legitimately be inferred.
        QVariantMap readingInfo;
        const auto installed = controller.assetCatalog().value(QStringLiteral("components")).toList();
        for (const QVariant& asset : installed) {
            const auto entry = asset.toMap();
            if (entry.value(QStringLiteral("id")).toString() == QStringLiteral("component.industrial.metric-card")) {
                readingInfo = entry;
                break;
            }
        }
        eng::check(!readingInfo.isEmpty(), "manual path obtains real installed metric-card asset");
        if (readingInfo.isEmpty()) return 1;
        readingInfo.insert(QStringLiteral("label"), QStringLiteral("阀位反馈 B"));
        readingInfo.insert(QStringLiteral("displayName"), QStringLiteral("阀位反馈 B"));
        readingInfo.insert(QStringLiteral("fromAssetCatalog"), true);
        readingInfo.insert(QStringLiteral("catalogSource"), QStringLiteral("installed"));
        // Fixture specifically tests adding a member to an unoccupied reading
        // target. Keep the real asset identity and declared property contract;
        // do not prepopulate its optional default direct Tag binding.
        readingInfo.insert(QStringLiteral("bindingModels"), QVariantList{});
        readingInfo.insert(QStringLiteral("objectRef"), manualId);
        QVariant placed;
        const bool valveOk = QMetaObject::invokeMethod(canvasPage, "insertCanvasComponent",
            Q_RETURN_ARG(QVariant, placed), Q_ARG(QVariant, QVariant(valveInfo)),
            Q_ARG(QVariant, QVariant(120)), Q_ARG(QVariant, QVariant(360)));
        QTest::qWait(150);
        const bool readingOk = QMetaObject::invokeMethod(canvasPage, "insertCanvasComponent",
            Q_RETURN_ARG(QVariant, placed), Q_ARG(QVariant, QVariant(readingInfo)),
            Q_ARG(QVariant, QVariant(420)), Q_ARG(QVariant, QVariant(360)));
        QTest::qWait(150);
        eng::check(valveOk && placed.toBool() && readingOk && placed.toBool(),
            "manual GUI path places device and reading widgets on the same target page");
        QString manualReadingId;
        bool manualObjectRefOk = false;
        for (const QVariant& w : canvasPage->property("canvasWidgets").toList()) {
            const QVariantMap wm = w.toMap();
            if (wm.value(QStringLiteral("label")).toString() == QStringLiteral("阀位反馈 B")) {
                manualReadingId = idOf(wm);
                manualObjectRefOk = wm.value(QStringLiteral("objectRef")).toString() == manualId;
            }
        }
        eng::check(!manualReadingId.isEmpty() && manualObjectRefOk,
            "manual widgets keep the stable object identity of the new device");
        eng::check(eng::invokeBool(window, "selectWidgetById", QVariant(manualReadingId)),
            "manual target selected on real canvas before member link");
        QVariant linked;
        const bool linkOk = QMetaObject::invokeMethod(window,
            "linkSelectedWidgetToMemberConnection", Q_RETURN_ARG(QVariant, linked),
            Q_ARG(QVariant, QVariant(manualConnectionId)), Q_ARG(QVariant, QVariant("value")));
        QTest::qWait(150);
        eng::check(linkOk && linked.toBool(),
            "manual GUI path binds its reading widget to the new object's own member connection");

        QMetaObject::invokeMethod(window, "selectWidgetById",
            Q_ARG(QVariant, QVariant(manualReadingId)));
        QTest::qWait(150);
        auto* openInstanceButton = visibleItem(window->contentItem(),
            QStringLiteral("inspectorOpenIndustrialObject"));
        eng::check(openInstanceButton && openInstanceButton->isEnabled(),
            "canvas industrial object exposes an inspector action to open its instance");
        const QByteArray evidenceDir = qgetenv("HUAYAN_MODEL_REUSE_EVIDENCE_DIR");
        if (!evidenceDir.isEmpty()) {
            const QString dir = QString::fromLocal8Bit(evidenceDir);
            QDir().mkpath(dir);
            window->grabWindow().save(dir + QStringLiteral("/inspector-industrial-object-action.png"), "PNG");
        }
        if (clickItem(window, openInstanceButton)) {
            QVariant openedKey;
            QMetaObject::invokeMethod(window, "objectTabKey", Q_RETURN_ARG(QVariant, openedKey),
                Q_ARG(QVariant, QVariant(QStringLiteral("industrialObject"))),
                Q_ARG(QVariant, QVariant(manualId)),
                Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))),
                Q_ARG(QVariant, QVariant(QString())));
            const QVariantMap typed = window->property("typedSelection").toMap();
            eng::check(window->property("activePageId").toString() == QStringLiteral("modelInstances")
                    && window->property("activeSessionKey").toString() == openedKey.toString()
                    && typed.value(QStringLiteral("resourceId")).toString() == manualId
                    && window->property("pendingModelSection").toString() == QStringLiteral("objectInstance")
                    && window->property("pendingModelObjectId").toString() == manualId,
                "inspector action opens the same object instance in a stable editor session");

            QObject *draftHost = window->findChild<QObject *>(QStringLiteral("pageHost"));
            QObject *draftPage = draftHost ? draftHost->property("item").value<QObject *>() : nullptr;
            QVariant draftSet;
            const bool draftWritten = draftPage && QMetaObject::invokeMethod(draftPage,
                "setParameterInput", Q_RETURN_ARG(QVariant, draftSet),
                Q_ARG(QVariant, QVariant(memberId)),
                Q_ARG(QVariant, QVariant(QStringLiteral("77.5"))),
                Q_ARG(QVariant, QVariant(false)));
            const int revisionBeforeDraft = controller.editingRevision();
            QVariantMap locateBack;
            locateBack.insert(QStringLiteral("screenId"), pageIdForReuse);
            locateBack.insert(QStringLiteral("widgetId"), manualReadingId);
            QMetaObject::invokeMethod(window, "navigateTo",
                Q_ARG(QVariant, QVariant(QStringLiteral("model.instance.locate"))),
                Q_ARG(QVariant, QVariant::fromValue(locateBack)));
            QTest::qWait(450);
            QMetaObject::invokeMethod(window, "activateObjectTab",
                Q_ARG(QVariant, QVariant(QStringLiteral("industrialObject"))),
                Q_ARG(QVariant, QVariant(manualId)),
                Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))),
                Q_ARG(QVariant, QVariant(QStringLiteral("调节阀 B"))),
                Q_ARG(QVariant, QVariant(QString())));
            QTest::qWait(450);
            QObject *returnHost = window->findChild<QObject *>(QStringLiteral("pageHost"));
            QObject *returnPage = returnHost ? returnHost->property("item").value<QObject *>() : nullptr;
            const QVariantMap restoredInputs = returnPage
                ? returnPage->property("parameterInputs").toMap() : QVariantMap();
            eng::check(draftWritten
                    && restoredInputs.value(memberId).toString() == QStringLiteral("77.5")
                    && controller.editingRevision() == revisionBeforeDraft,
                "uncommitted parameter input survives canvas roundtrip without touching authority");
        }
        manualActions += 5;
    }
    const qint64 manualMs = manualTimer.elapsed();
    QMetaObject::invokeMethod(window, "activatePage",
        Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))));
    QTest::qWait(300);
    auto* objectsSection = visibleItem(window->contentItem(),
        QStringLiteral("modelSection-objects"));
    if (objectsSection) clickItem(window, objectsSection);
    QTest::qWait(150);
    reuseButton = visibleItem(window->contentItem(),
        QStringLiteral("reuseSameTypeObjectButton"));
    eng::check(reuseButton && reuseButton->isEnabled(),
        "reuse button still available after workbench page switching");

    // 手工创建会切换选中对象；复用前重新选中源对象。
    QMetaObject::invokeMethod(window, "activateObjectTab",
        Q_ARG(QVariant, QVariant(QStringLiteral("industrialObject"))),
        Q_ARG(QVariant, QVariant(sourceId)),
        Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("调节阀 A"))),
        Q_ARG(QVariant, QVariant(QString())));
    QTest::qWait(350);

    const int before = controller.editingObjectInstances().size();
    revision = controller.editingRevision();
    int reuseActions = 0;
    int reuseOpens = 0;
    int recoveryActions = 0;
    qint64 recoveryMs = 0;
    int conflictChecks = 0;
    QElapsedTimer reuseTimer;

    QVariantMap conflictingNames;
    conflictingNames.insert(sourceConnectionId, QStringLiteral("阀位反馈"));
    const int beforeConflict = controller.editingRevision();
    const QVariantMap conflictResult = controller.reuseObjectInstanceDraftNamed(
        sourceId, appId, roleId, pageIdForReuse, QStringLiteral("冲突测试"),
        QVariantMap(), conflictingNames, beforeConflict);
    eng::check(conflictResult.isEmpty()
            && controller.lastError() == QStringLiteral("REUSE_POINT_NAME_EXISTS")
            && controller.editingRevision() == beforeConflict,
        "explicit duplicate point name rejects atomically with an accurate reason");
    ++conflictChecks;

    const int beforeStalePage = controller.editingRevision();
    const QVariantMap stalePageResult = controller.reuseObjectInstanceDraftNamed(
        sourceId, appId, roleId, QStringLiteral("page-does-not-exist"),
        QStringLiteral("失效画面测试"), QVariantMap(), QVariantMap(), beforeStalePage);
    eng::check(stalePageResult.isEmpty()
            && controller.lastError() == QStringLiteral("REUSE_TARGET_PAGE_NOT_FOUND")
            && controller.editingRevision() == beforeStalePage
            && controller.editingObjectInstances().size() == before,
        "stale nonempty reuse target page rejects atomically instead of silently creating model-only reuse");

    const QVariantMap beforeStaleOverride = controller.editingDocument();
    const int staleOverrideRevision = controller.editingRevision();
    const QVariantMap staleNames{{QStringLiteral("connection-does-not-exist"),
                                 QStringLiteral("过期点位名称")}};
    const QVariantMap staleOverrideResult = controller.reuseObjectInstanceDraftNamed(
        sourceId, appId, roleId, pageIdForReuse, QStringLiteral("过期命名测试"),
        QVariantMap(), staleNames, staleOverrideRevision);
    eng::check(staleOverrideResult.isEmpty()
            && controller.lastError() == QStringLiteral("REUSE_POINT_OVERRIDE_NOT_FOUND")
            && controller.editingRevision() == staleOverrideRevision
            && controller.editingDocument() == beforeStaleOverride,
        "stale point name override rejects without modifying any engineering state");

    // Both formal and unsaved editor Tag bindings must block mixed reuse.
    for (const QString &bindingKey : {QStringLiteral("bindingModels"), QStringLiteral("bindings")}) {
        QVariantMap mixedSeed = beforeStaleOverride;
        QVariantMap mixedProject = mixedSeed.value(QStringLiteral("project")).toMap();
        QVariantList mixedPages = mixedProject.value(QStringLiteral("pages")).toList();
        bool injected = false;
        for (QVariant &pv : mixedPages) {
            QVariantMap page = pv.toMap();
            if (idOf(page) != pageIdForReuse) continue;
            QVariantList items = page.value(QStringLiteral("items")).toList();
            for (QVariant &iv : items) {
                QVariantMap item = iv.toMap();
                if (idOf(item) != QStringLiteral("valve-widget")) continue;
                item.insert(bindingKey, QVariantList{QVariantMap{
                    {QStringLiteral("sourceRef"), QStringLiteral("阀位反馈")},
                    {QStringLiteral("targetProperty"), QStringLiteral("value")}}});
                iv = item;
                injected = true;
            }
            page.insert(QStringLiteral("items"), items);
            pv = page;
        }
        mixedProject.insert(QStringLiteral("pages"), mixedPages);
        mixedSeed.insert(QStringLiteral("project"), mixedProject);
        ProjectDocumentController mixedController;
        eng::check(injected && mixedController.beginEditing(mixedSeed),
            "mixed reuse fixture retains the selected source widget");
        const QVariantMap mixedBefore = mixedController.editingDocument();
        const int mixedRevision = mixedController.editingRevision();
        const QVariantMap mixedResult = mixedController.reuseObjectInstanceDraftNamed(
            sourceId, appId, roleId, pageIdForReuse, QStringLiteral("混合绑定测试"),
            QVariantMap(), QVariantMap(), mixedRevision);
        eng::check(mixedResult.isEmpty()
                && mixedController.lastError() == QStringLiteral("REUSE_MIXED_TAG_REFERENCE")
                && mixedController.editingRevision() == mixedRevision
                && mixedController.editingDocument() == mixedBefore,
            "mixed ordinary Tag binding rejects atomically before reuse");
    }

    reuseTimer.start();
    if (clickItem(window, reuseButton)) {
        ++reuseActions;
        ++reuseOpens;
    }
    QTest::qWait(280);
    auto* nameField = visibleItem(window->contentItem(), QStringLiteral("reuseNameField"));
    eng::check(nameField && nameField->isVisible(), "reuse configuration exposes an editable name");
    auto* roleHost = window->findChild<QObject*>(QStringLiteral("pageHost"));
    QObject* rolePage = roleHost ? roleHost->property("item").value<QObject*>() : nullptr;
    const QVariantList roleCandidates = rolePage ? rolePage->property("reuseCandidates").toList() : QVariantList();
    eng::check(roleCandidates.size() == 1
            && roleCandidates.first().toMap().value(QStringLiteral("label")).toString()
                .contains(QStringLiteral("调节角色"))
            && roleCandidates.first().toMap().value(QStringLiteral("label")).toString()
                .contains(QStringLiteral("2/4")),
        "role label uses definition name and exact capacity, not instance id");
    auto* parameterField = visibleItem(window->contentItem(),
        QStringLiteral("reuseParameter-") + memberId);
    eng::check(parameterField && parameterField->isVisible(),
        "reuse configuration exposes an editable configurable parameter");
    if (parameterField && parameterField->isVisible()) {
        reuseActions += typeText(window, parameterField, QStringLiteral("91.5"));
        QTest::qWait(100);
    }
    auto* cancelButton = visibleItem(window->contentItem(), QStringLiteral("cancelReuseButton"));
    eng::check(cancelButton && clickItem(window, cancelButton), "cancel reuse clicked by real pointer");
    if (cancelButton) ++reuseActions;
    eng::check(controller.editingObjectInstances().size() == before
            && controller.editingRevision() == revision,
        "cancel leaves the editing authority unchanged");
    if (clickItem(window, reuseButton)) {
        ++reuseActions;
        ++reuseOpens;
    }
    eng::check(reuseOpens >= 2, "reuse configuration reopened");
    recoveryActions = reuseActions;
    recoveryMs = reuseTimer.elapsed();
    reuseActions = 0;
    reuseTimer.restart();
    QTest::qWait(280);
    auto* parameterFieldAgain = visibleItem(window->contentItem(),
        QStringLiteral("reuseParameter-") + memberId);
    if (parameterFieldAgain && parameterFieldAgain->isVisible()) {
        reuseActions += typeText(window, parameterFieldAgain, QStringLiteral("91.5"));
        QTest::qWait(100);
    }
    auto* pointNameField = visibleItem(window->contentItem(),
        QStringLiteral("reusePointName-") + sourceConnectionId);
    eng::check(pointNameField && pointNameField->isVisible(),
        "reuse configuration exposes an editable point name");
    if (pointNameField && pointNameField->isVisible()) {
        reuseActions += typeText(window, pointNameField, QStringLiteral("custompoint"));
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier, 20);
        QTest::keyClick(window, Qt::Key_Backspace, Qt::NoModifier, 20);
        QTest::qWait(100);
        eng::check(pointNameField->isVisible(),
            "point name input row survives clearing the value");
        reuseActions += typeText(window, pointNameField, QStringLiteral("custompoint"));
        QTest::qWait(100);
    }
    // 复用范围必须显式选择；未选择时确认不得创建新对象（"不把无目标变成成功"）。
    const QVariantList instancesBeforeUnselected = controller.editingObjectInstances();
    auto* confirmButton = visibleItem(window->contentItem(), QStringLiteral("confirmReuseButton"));
    eng::check(confirmButton && clickItem(window, confirmButton), "confirm reuse clicked without scope is rejected");
    if (confirmButton) ++reuseActions;
    QTest::qWait(120);
    eng::check(controller.editingObjectInstances().size() == instancesBeforeUnselected.size(),
        "confirm reuse without explicit scope creates no object");
    // 通过真实指针选择带画面复用（index 0 为"仅复用模型"，index 1+ 为具体画面）。
    auto* scopeCombo = visibleItem(window->contentItem(), QStringLiteral("reuseScopeCombo"));
    eng::check(scopeCombo && scopeCombo->isVisible(), "reuse scope selector is visible");
    if (scopeCombo && clickItem(window, scopeCombo)) {
        ++reuseActions;
        QTest::keyClick(window, Qt::Key_Down, Qt::NoModifier, 20);
        QTest::keyClick(window, Qt::Key_Enter, Qt::NoModifier, 20);
        ++reuseActions;
        QTest::qWait(120);
    }
    confirmButton = visibleItem(window->contentItem(), QStringLiteral("confirmReuseButton"));
    eng::check(confirmButton && clickItem(window, confirmButton), "confirm reuse clicked by real pointer");
    if (confirmButton) ++reuseActions;
    QTest::qWait(350);
    const qint64 reuseMs = reuseTimer.elapsed();
    const QVariantList after = controller.editingObjectInstances();
    eng::check(after.size() == before + 1, "GUI confirm creates exactly one independent object");
    if (after.size() != before + 1) return 1;
    QString newId;
    for (const QVariant& v : after) {
        const QVariantMap o = v.toMap();
        if (o.value(QStringLiteral("name")).toString() == QStringLiteral("调节阀 A 复用"))
            newId = idOf(o);
    }
    eng::check(!newId.isEmpty() && newId != manualId && newId != sourceId,
        "reuse identity is distinct from the manually created object");
    bool liveTagFound = false;
    for (const QVariant& tv : window->property("projectTags").toList()) {
        if (tv.toMap().value(QStringLiteral("name")).toString() == QStringLiteral("custompoint"))
            liveTagFound = true;
    }
    eng::check(liveTagFound,
        "reuse point reaches Shell tag projection before save or reopen");
    const QVariantMap created = findById(after, newId);
    eng::check(created.value(QStringLiteral("parameterValues")).toMap()
            .value(memberId).toDouble() == 91.5
        && findById(after, sourceId).value(QStringLiteral("parameterValues")).toMap()
            .value(memberId).toDouble() == 42.5
        && created.value(QStringLiteral("typeRef")).toMap()
            == findById(after, sourceId).value(QStringLiteral("typeRef")).toMap(),
        "GUI reuse applies the edited parameter without changing the source");

    // 同源连续复用：角色容量足够，第二次复用必须生成独立身份且不复用点位名。
    const QVariantMap second = controller.reuseObjectInstanceDraft(sourceId, appId, roleId,
        pageIdForReuse, QStringLiteral("调节阀 A 复用二"), QVariantMap(),
        controller.editingRevision());
    const QString secondId = idOf(second);
    eng::check(!secondId.isEmpty() && secondId != newId && secondId != sourceId
            && secondId != manualId,
        "second reuse from the same source creates a distinct object identity");

    auto* save = visibleItem(window->contentItem(), QStringLiteral("topbar-save"));
    eng::check(save && clickItem(window, save), "actual top-bar save clicked after GUI reuse");
    QTest::qWait(250);

    ProjectDocumentController reopened;
    const QVariantMap doc = reopened.loadProject(path);
    eng::check(reopened.beginEditing(doc), "independent Controller reopens saved GUI reuse");
    eng::check(reopened.editingObjectInstances().size() == before + 2
        && findById(reopened.editingObjectInstances(), newId).value(QStringLiteral("parameterValues"))
            .toMap().value(memberId).toDouble() == 91.5
        && !findById(reopened.editingObjectInstances(), secondId).isEmpty(),
        "GUI reuse edited parameter and second reuse survive complete save + reopen");
    const QVariantList connections = reopened.editingMeasurementConnections();
    QString newConnectionId;
    for (const QVariant& v : connections) {
        const QVariantMap c = v.toMap();
        if (idOf(c) == sourceConnectionId) continue;
        if (c.value(QStringLiteral("target")).toMap()
                .value(QStringLiteral("objectInstanceId")).toString() == newId)
            newConnectionId = idOf(c);
    }
    eng::check(connections.size() == 4 && !newConnectionId.isEmpty(),
        "manual and reused objects each have an independent member connection");
    bool refOk = false, sourceUnconfigured = true;
    for (const QVariant& v : reopened.editingMemberPresentationRefs()) {
        if (v.toMap().value(QStringLiteral("connectionId")).toString() == newConnectionId)
            refOk = true;
    }
    for (const QVariant& v : connections) {
        const QVariantMap source = v.toMap().value(QStringLiteral("source")).toMap();
        if (source.contains(QStringLiteral("dataSourceId")) || source.contains(QStringLiteral("tagPath")))
            sourceUnconfigured = false;
    }
    eng::check(refOk && sourceUnconfigured,
        "reused presentation reference maps to the new connection with an unconfigured source");

    QStringList reusedPointNames;
    const QVariant canonicalDataValue = doc.value(QStringLiteral("canonicalContent")).toMap()
        .value(QStringLiteral("data"));
    const QJsonObject canonicalData = canonicalDataValue.userType() == QMetaType::QString
        ? QJsonDocument::fromJson(canonicalDataValue.toString().toUtf8()).object()
        : QJsonDocument::fromVariant(canonicalDataValue).object();
    for (const QJsonValue& tv : canonicalData.value(QStringLiteral("tags")).toArray()) {
        const QString tagName = tv.toObject().value(QStringLiteral("name")).toString();
        if (!tagName.isEmpty() && tagName != QStringLiteral("阀位反馈"))
            reusedPointNames.append(tagName);
    }
    QStringList uniquePointNames = reusedPointNames;
    uniquePointNames.removeDuplicates();
    eng::check(reusedPointNames.size() >= 2 && uniquePointNames.size() == reusedPointNames.size(),
        "consecutive reuse generates unique point names for the same source");
    bool customPointNamed = false;
    for (const QJsonValue& tv : canonicalData.value(QStringLiteral("tags")).toArray()) {
        if (tv.toObject().value(QStringLiteral("name")).toString() == QStringLiteral("custompoint"))
            customPointNamed = true;
    }
    eng::check(customPointNamed,
        "point name typed in the reuse configuration persists after reopen");

    bool manualHasRole = false, manualHasConnection = false;
    const QVariantList reopenedApps = reopened.editingApplicationInstances();
    for (const QVariant& av : reopenedApps) {
        for (const QVariant& r : av.toMap().value(QStringLiteral("roleAssignments")).toList()) {
            if (r.toMap().value(QStringLiteral("objectInstanceId")).toString() == manualId)
                manualHasRole = true;
        }
    }
    for (const QVariant& c : connections) {
        if (c.toMap().value(QStringLiteral("target")).toMap()
                .value(QStringLiteral("objectInstanceId")).toString() == manualId)
            manualHasConnection = true;
    }
    eng::check(manualHasRole && manualHasConnection,
        "manual GUI path assigns the role and creates the member connection independently");
    bool manualWidgetOk = false, manualRefOk = false;
    const QVariantList manualPages = reopened.editingDocument()
        .value(QStringLiteral("project")).toMap().value(QStringLiteral("pages")).toList();
    for (const QVariant& pv : manualPages) {
        const QVariantMap pm = pv.toMap();
        if (pm.value(QStringLiteral("id")).toString() != pageIdForReuse) continue;
        for (const QVariant& iv : pm.value(QStringLiteral("items")).toList()) {
            const QVariantMap im = iv.toMap();
            if (im.value(QStringLiteral("objectRef")).toString() == manualId
                    && im.value(QStringLiteral("label")).toString() == QStringLiteral("阀位反馈 B"))
                manualWidgetOk = true;
        }
    }
    for (const QVariant& rv : reopened.editingMemberPresentationRefs()) {
        const QVariantMap rm = rv.toMap();
        if (rm.value(QStringLiteral("connectionId")).toString() == manualConnectionId
                && rm.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value"))
            manualRefOk = true;
    }
    eng::check(manualWidgetOk && manualRefOk,
        "manual GUI path keeps its canvas widget and member reference after save + reopen");
    QVariantMap sessionOverride;
    sessionOverride.insert(memberId, QVariant(77.7));
    const int sessionRevision = controller.editingRevision();
    eng::check(!controller.updateEditingObjectInstanceDraft(newId, sessionOverride, sessionRevision).isEmpty(),
        "object edit advances the editing revision used by the session");
    QMetaObject::invokeMethod(window, "activateObjectTab",
        Q_ARG(QVariant, QVariant(QStringLiteral("industrialObject"))),
        Q_ARG(QVariant, QVariant(newId)),
        Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("调节阀 A 复用"))),
        Q_ARG(QVariant, QVariant(QString())));
    QTest::qWait(200);
    eng::check(window->property("typedSelection").toMap().value(QStringLiteral("revision")).toInt()
            == controller.editingRevision(),
        "re-activating the same object tab refreshes its revision without rebinding identity");
    // Bug25: use the genuine selector/editor for a second object of the same
    // type. The first object's value and every connection identity must remain
    // unchanged; then an actual save and independent reopen prove durability.
    const QVariantList instancesBeforeEdit = controller.editingObjectInstances();
    int manualIndex = -1;
    for (int i = 0; i < instancesBeforeEdit.size(); ++i)
        if (idOf(instancesBeforeEdit.at(i).toMap()) == manualId) manualIndex = i;
    const QVariant sourceValueBefore = findById(instancesBeforeEdit, sourceId)
        .value(QStringLiteral("parameterValues")).toMap().value(memberId);
    const QVariantList connectionsBeforeEdit = controller.editingMeasurementConnections();
    const int beforeSwitchRevision = controller.editingRevision();
    auto* firstDraftField = visibleItem(window->contentItem(), QStringLiteral("instanceParameter-") + memberId);
    eng::check(firstDraftField && typeText(window, firstDraftField, QStringLiteral("91.5")) > 0
        && controller.editingRevision() == beforeSwitchRevision,
        "Bug25 existing object tab stores a distinct uncommitted parameter draft");
    auto* picker = visibleItem(window->contentItem(), QStringLiteral("objectParameterPicker"));
    eng::check(picker && picker->property("count").toInt() == instancesBeforeEdit.size()
        && selectPickerIndex(window, picker, manualIndex)
        && modelPage(window) && modelPage(window)->property("selectedObjectId").toString() == manualId
        && activeInstanceSession(window, QStringLiteral("industrialObject"), manualId, QStringLiteral("manual")),
        "Bug25 actual nonempty multi-instance dropdown selects the intended object by stable ID and active tab");
    auto* firstTab = visibleItem(window->contentItem(), QStringLiteral("editorTabTitle-")
        + instanceSessionKey(window, QStringLiteral("industrialObject"), newId));
    const bool firstTabClicked = firstTab && clickItem(window, firstTab);
    QTest::qWait(200);
    eng::check(firstTabClicked
        && activeInstanceSession(window, QStringLiteral("industrialObject"), newId, QStringLiteral("调节阀 A 复用"))
        && modelPage(window) && modelPage(window)->property("selectedObjectId").toString() == newId
        && contextField(window, QStringLiteral("工业对象")) == QStringLiteral("调节阀 A 复用")
        && modelPage(window)->property("parameterInputs").toMap().value(memberId).toString() == QStringLiteral("91.5")
        && controller.editingRevision() == beforeSwitchRevision,
        "Bug25 actual old tab restores its own context and draft without authority writes");
    picker = visibleItem(window->contentItem(), QStringLiteral("objectParameterPicker"));
    eng::check(selectPickerIndex(window, picker, manualIndex)
        && activeInstanceSession(window, QStringLiteral("industrialObject"), manualId, QStringLiteral("manual"))
        && modelPage(window) && modelPage(window)->property("selectedObjectId").toString() == manualId
        && modelPage(window)->property("parameterInputs").toMap().value(memberId).toString() != QStringLiteral("91.5"),
        "Bug25 returning to manual restores its independent draft and active tab");
    eng::check(!visibleItem(window->contentItem(), QStringLiteral("selectedInstanceIdentity"))
        && contextField(window, QStringLiteral("对象身份")).isEmpty(),
        "ZT111 raw object identity not duplicated in ordinary editor or inspector");
    eng::check(clickItem(window, visibleItem(window->contentItem(), QStringLiteral("advancedObjectIdentityButton"))),
        "ZT111 open advanced selected-object identity");
    auto* identity = visibleItem(window->contentItem(), QStringLiteral("selectedInstanceIdentity"));
    auto* summary = visibleItem(window->contentItem(), QStringLiteral("selectedInstanceConnectionSummary"));
    eng::check(identity && identity->property("text").toString().contains(manualId)
        && !identity->property("text").toString().contains(sourceId)
        && summary && summary->property("text").toString().startsWith(QStringLiteral("1 条"))
        && contextField(window, QStringLiteral("工业对象")) == QStringLiteral("manual")
        && contextField(window, QStringLiteral("采集连接")).startsWith(QStringLiteral("1 条")),
        "Bug25 selected object identity and one member connection replace the other object's context");
    eng::check(clickItem(window, visibleItem(window->contentItem(), QStringLiteral("copyObjectIdentityButton")))
        && QGuiApplication::clipboard()->text() == manualId,
        "ZT111 copy exact current object identity without editing authority");
    clickItem(window, visibleItem(window->contentItem(), QStringLiteral("advancedObjectIdentityButton")));
    eng::check(visibleItem(window->contentItem(), QStringLiteral("selectedInstanceConnection-") + manualConnectionId)
        && !visibleItem(window->contentItem(), QStringLiteral("selectedInstanceConnection-") + sourceConnectionId),
        "Bug25 visible member rows belong only to the selected object");
    auto* editField = visibleItem(window->contentItem(), QStringLiteral("instanceParameter-") + memberId);
    auto* update = visibleItem(window->contentItem(), QStringLiteral("updateInstanceParametersButton"));
    const int beforeEditRevision = controller.editingRevision();
    eng::check(editField && typeText(window, editField, QStringLiteral("83.25")) > 0
        && update && update->isEnabled() && clickItem(window, update),
        "Bug25 real independent parameter editor and Update button used");
    const auto afterEdit = controller.editingObjectInstances();
    eng::check(controller.editingRevision() == beforeEditRevision + 1
        && findById(afterEdit, manualId).value(QStringLiteral("parameterValues"))
               .toMap().value(memberId).toDouble() == 83.25
        && findById(afterEdit, sourceId).value(QStringLiteral("parameterValues"))
               .toMap().value(memberId) == sourceValueBefore
        && controller.editingMeasurementConnections() == connectionsBeforeEdit
        && activeInstanceSession(window, QStringLiteral("industrialObject"), manualId, QStringLiteral("manual"))
        && contextField(window, QStringLiteral("工业对象")) == QStringLiteral("manual"),
        "Bug25 one selected instance changed, other instance and connections unchanged, tab/context match");
    captureInstanceEvidence(window, QStringLiteral("instance-parameter-updated.png"));
    auto* saveUpdated = visibleItem(window->contentItem(), QStringLiteral("topbar-save"));
    eng::check(saveUpdated && saveUpdated->isEnabled() && clickItem(window, saveUpdated),
        "Bug25 actual top-bar save persists selected-object parameter change");
    QTest::qWait(250);
    ProjectDocumentController reopenedEdited;
    const QVariantMap editedDoc = reopenedEdited.loadProject(path);
    eng::check(reopenedEdited.beginEditing(editedDoc)
        && findById(reopenedEdited.editingObjectInstances(), manualId)
            .value(QStringLiteral("parameterValues")).toMap().value(memberId).toDouble() == 83.25
        && findById(reopenedEdited.editingObjectInstances(), sourceId)
            .value(QStringLiteral("parameterValues")).toMap().value(memberId) == sourceValueBefore
        && reopenedEdited.editingMeasurementConnections() == connectionsBeforeEdit,
        "Bug25 independent reopen preserves changed/unchanged instance values and connections");

    // A new project with the same contained object IDs is deliberately the
    // difficult cross-project case: selection/drafts must not follow those IDs.
    const QString otherPath = dir.filePath(QStringLiteral("independent-project.hy"));
    const QString otherProjectId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QFile savedProject(path);
    QFile otherProject(otherPath);
    bool otherReady = false;
    if (savedProject.open(QIODevice::ReadOnly)) {
        auto obj = QJsonDocument::fromJson(savedProject.readAll()).object();
        auto metadata = obj.value(QStringLiteral("metadata")).toObject();
        metadata.insert(QStringLiteral("id"), otherProjectId);
        metadata.insert(QStringLiteral("name"), QStringLiteral("Independent selection fixture"));
        obj.insert(QStringLiteral("metadata"), metadata);
        if (otherProject.open(QIODevice::WriteOnly)) {
            const QByteArray bytes = QJsonDocument(obj).toJson(QJsonDocument::Indented);
            otherReady = otherProject.write(bytes) == bytes.size();
            otherProject.close();
        }
    }
    eng::check(otherReady, "Bug25 isolated second project with overlapping object IDs prepared");
    if (otherReady) {
        eng::openAndLoad(window, otherPath);
        QMetaObject::invokeMethod(window, "activatePage",
            Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))));
        QTest::qWait(450);
        auto* otherRow = visibleItem(window->contentItem(), QStringLiteral("openObjectWorkspace-") + manualId);
        auto* otherUpdate = visibleItem(window->contentItem(), QStringLiteral("updateInstanceParametersButton"));
        QObject* otherPage = modelPage(window);
        eng::check(window->property("currentProject").toMap().value(QStringLiteral("projectId")).toString() == otherProjectId
            && otherRow && otherRow->isEnabled()
            && otherPage && otherPage->property("selectedObjectId").toString().isEmpty()
            && otherPage->property("parameterInputs").toMap().isEmpty()
            && !otherUpdate
            && contextField(window, QStringLiteral("采集连接")).isEmpty(),
            "Bug25 cross-project transition clears identity, draft and context despite overlapping object IDs");
        captureInstanceEvidence(window, QStringLiteral("instance-cross-project-unselected.png"));
    }

    // ZT111: real canonical engineering examples, opening a row and its actual
    // connection via mouse, then restoring the same object session through the tab.
    auto openCollectionCopy = [&](const QString& sample, const QString& copy) {
        const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT) + "/examples/projects/" + sample;
        if (!QFile::copy(src, copy)) return false;
        eng::openAndLoad(window, copy);
        QMetaObject::invokeMethod(window, "activatePage",
            Q_ARG(QVariant, QVariant(QStringLiteral("modelInstances"))));
        QTest::qWait(300);
        return window->property("projectReady").toBool() && modelPage(window);
    };
    const QString conveyorPath = dir.filePath(QStringLiteral("conveyor-workbench.hy"));
    window->resize(1366, 768);
    appearance.setDesired(QStringLiteral("Dark"));
    eng::check(openCollectionCopy(QStringLiteral("conveyor-monitoring-canonical.hy"), conveyorPath),
        "ZT111 open real conveyor project collection at 1366 dark");
    const auto conveyors = controller.editingObjectInstances();
    const auto conveyorConnections = controller.editingMeasurementConnections();
    const int conveyorRevision = controller.editingRevision();
    QString conveyor1, conveyor2, conn1, conn2;
    QStringList firstConnectionIds;
    for (const auto& v : conveyors) {
        const auto o = v.toMap();
        if (o.value("name").toString() == "CONVEYOR-1") conveyor1 = idOf(o);
        if (o.value("name").toString() == "CONVEYOR-2") conveyor2 = idOf(o);
    }
    for (const auto& v : conveyorConnections) {
        const auto c = v.toMap();
        if (c.value("target").toMap().value("objectInstanceId") == conveyor1) {
            firstConnectionIds << idOf(c);
            if (conn1.isEmpty()) conn1 = idOf(c);
        }
        if (c.value("target").toMap().value("objectInstanceId") == conveyor2 && conn2.isEmpty()) conn2 = idOf(c);
    }
    eng::check(conveyors.size() == 2 && conveyorConnections.size() == 6 && !conveyor1.isEmpty() && !conveyor2.isEmpty()
        && visibleItem(window->contentItem(), "openObjectWorkspace-" + conveyor1)
        && visibleItem(window->contentItem(), "openObjectWorkspace-" + conveyor2),
        "ZT111 actual two conveyor rows and six connections");
    captureInstanceEvidence(window, QStringLiteral("zt111-conveyor-collection-dark-1366.png"));
    eng::check(clickItem(window, visibleItem(window->contentItem(), "openObjectWorkspace-" + conveyor1))
        && activeInstanceSession(window, "industrialObject", conveyor1, "CONVEYOR-1")
        && contextField(window, QStringLiteral("采集连接")).startsWith(QStringLiteral("3 条")),
        "ZT111 one actual row click opens conveyor 1 with its three connections");
    eng::check(visibleItem(window->contentItem(), "configureObjectConnection-" + conn1)
        && !visibleItem(window->contentItem(), "configureObjectConnection-" + conn2),
        "ZT111 selected conveyor shows only its own member configuration action");
    auto* viewport = visibleItem(window->contentItem(), QStringLiteral("objectWorkbenchScroll"));
    bool allRowsFit = viewport && firstConnectionIds.size() == 3;
    bool pointUnitTruthful = false;
    for (const auto& id : firstConnectionIds) {
        auto* row = visibleItem(window->contentItem(), "selectedInstanceConnection-" + id);
        auto* unit = visibleItem(window->contentItem(), "memberTypeUnit-" + id);
        if (unit && unit->property("text").toString().contains(QStringLiteral("点位 m/s"))) pointUnitTruthful = true;
        if (!row || !viewport) { allRowsFit = false; continue; }
        const QPointF top = row->mapToItem(viewport, QPointF(0, 0));
        const QPointF bottom = row->mapToItem(viewport, QPointF(row->width(), row->height()));
        allRowsFit = allRowsFit && top.x() >= -1 && top.y() >= -1
            && bottom.x() <= viewport->width() + 1 && bottom.y() <= viewport->height() + 1;
    }
    eng::check(allRowsFit && pointUnitTruthful,
        "ZT111 1366 all three real member rows fully visible; speed unit explicitly attributed to point");
    captureInstanceEvidence(window, QStringLiteral("zt111-conveyor-detail-dark-1366.png"));
    auto* locate = visibleItem(window->contentItem(), "configureObjectConnection-" + conn1);
    auto* secondLocate = firstConnectionIds.size() > 1
        ? visibleItem(window->contentItem(), "configureObjectConnection-" + firstConnectionIds.at(1)) : nullptr;
    if (locate) locate->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_Tab);
    QTest::qWait(100);
    eng::check(secondLocate && secondLocate->hasActiveFocus(), "ZT111 Tab reaches next real configuration command");
    QTest::keyClick(window, Qt::Key_Backtab);
    QTest::qWait(80);
    eng::check(locate && locate->hasActiveFocus(), "ZT111 Backtab returns to original configuration action");
    captureInstanceEvidence(window, QStringLiteral("zt111-conveyor-keyboard-focus-dark-1366.png"));
    QTest::keyClick(window, Qt::Key_Return);
    QTest::qWait(250);
    eng::check(window->property("activePageId").toString() == QStringLiteral("dataSources"),
        "ZT111 actual keyboard Enter opens existing data source workspace");
    auto* editor = window->findChild<QObject*>("memberConnectionEditor");
    eng::check(editor && editor->property("selectedConnectionId").toString() == conn1,
        "ZT111 actual data editor selects exact originating connection");
    const auto connectionSessionKey = [&](const QString& conn, const QString& parent) {
        QVariant key;
        QMetaObject::invokeMethod(window, "objectTabKey", Q_RETURN_ARG(QVariant, key),
            Q_ARG(QVariant, QVariant(QStringLiteral("connection"))), Q_ARG(QVariant, QVariant(conn)),
            Q_ARG(QVariant, QVariant(QStringLiteral("dataSources"))), Q_ARG(QVariant, QVariant(parent)));
        return key.toString();
    };
    const auto connectionTabMatches = [&](const QString& conn, const QString& parent, const QString& title) {
        const auto session = window->property("activeEditorSession").toMap();
        const auto typed = window->property("typedSelection").toMap();
        auto* titleItem = visibleItem(window->contentItem(),
            "editorTabTitle-" + connectionSessionKey(conn, parent));
        bool visibleTitle = false;
        if (titleItem)
            for (const QQuickItem* child : titleItem->childItems())
                if (child->isVisible() && child->property("text").toString() == title) visibleTitle = true;
        return session.value("key") == connectionSessionKey(conn, parent)
            && session.value("title").toString() == title
            && typed.value("resourceKind").toString() == QStringLiteral("connection")
            && typed.value("resourceId").toString() == conn
            && typed.value("parentId").toString() == parent
            && visibleTitle;
    };
    eng::check(connectionTabMatches(conn1, conveyor1, QStringLiteral("CONVEYOR-1 · 带速 · conveyor1.speed")),
        "ZT111 constituent member tab uses actual object/member/point name, not connection UUID");
    QVariant unresolvedTitle;
    eng::check(QMetaObject::invokeMethod(window, "connectionTabTitle", Q_RETURN_ARG(QVariant, unresolvedTitle),
            Q_ARG(QVariant, QVariant(conn1)), Q_ARG(QVariant, QVariant(conveyor2)))
        && unresolvedTitle.toString() == QStringLiteral("成员连接未解析"),
        "ZT111 mismatched real connection parent cannot project an incorrect name or UUID");
    captureInstanceEvidence(window, QStringLiteral("zt111-conveyor-connection1-named-dark-1366.png"));
    auto* conveyorTab = visibleItem(window->contentItem(), "editorTabTitle-" + instanceSessionKey(window, "industrialObject", conveyor1));
    eng::check(clickItem(window, conveyorTab)
        && activeInstanceSession(window, "industrialObject", conveyor1, "CONVEYOR-1")
        && visibleItem(window->contentItem(), "selectedInstanceConnection-" + conn1),
        "ZT111 actual object tab returns to original member context");
    eng::check(clickItem(window, visibleItem(window->contentItem(), "backToObjectCollection"))
        && clickItem(window, visibleItem(window->contentItem(), "openObjectWorkspace-" + conveyor2))
        && activeInstanceSession(window, "industrialObject", conveyor2, "CONVEYOR-2")
        && visibleItem(window->contentItem(), "selectedInstanceConnection-" + conn2)
        && !visibleItem(window->contentItem(), "selectedInstanceConnection-" + conn1)
        && controller.editingRevision() == conveyorRevision
        && controller.editingMeasurementConnections() == conveyorConnections,
        "ZT111 second object opens independently and pure navigation never modifies authority");
    appearance.setDesired(QStringLiteral("Light")); window->resize(1920, 1080); QTest::qWait(180);
    eng::check(clickItem(window, visibleItem(window->contentItem(), "configureObjectConnection-" + conn2))
        && connectionTabMatches(conn2, conveyor2, QStringLiteral("CONVEYOR-2 · 带速 · conveyor2.speed"))
        && connectionSessionKey(conn1, conveyor1) != connectionSessionKey(conn2, conveyor2),
        "ZT111 second same-member connection has distinct stable name and key");
    captureInstanceEvidence(window, QStringLiteral("zt111-conveyor-two-named-connections-light-1920.png"));
    auto* conn1Tab = visibleItem(window->contentItem(), "editorTabTitle-" + connectionSessionKey(conn1, conveyor1));
    eng::check(clickItem(window, conn1Tab)
        && connectionTabMatches(conn1, conveyor1, QStringLiteral("CONVEYOR-1 · 带速 · conveyor1.speed"))
        && window->findChild<QObject*>("memberConnectionEditor")
        && window->findChild<QObject*>("memberConnectionEditor")->property("selectedConnectionId").toString() == conn1,
        "ZT111 reactivating first named tab returns to its own data connection");
    auto* closeConn1 = visibleItem(window->contentItem(), "editorTabClose-" + connectionSessionKey(conn1, conveyor1));
    eng::check(clickItem(window, closeConn1)
        && !visibleItem(window->contentItem(), "editorTabTitle-" + connectionSessionKey(conn1, conveyor1))
        && visibleItem(window->contentItem(), "editorTabTitle-" + connectionSessionKey(conn2, conveyor2))
        && controller.editingMeasurementConnections() == conveyorConnections,
        "ZT111 closing first named tab leaves the second and unchanged connection authority");
    auto* conveyor2Tab = visibleItem(window->contentItem(), "editorTabTitle-" + instanceSessionKey(window, "industrialObject", conveyor2));
    eng::check(clickItem(window, conveyor2Tab)
        && activeInstanceSession(window, "industrialObject", conveyor2, "CONVEYOR-2")
        && visibleItem(window->contentItem(), "selectedInstanceConnection-" + conn2),
        "ZT111 after independent connection close original object return remains correct");
    captureInstanceEvidence(window, QStringLiteral("zt111-conveyor-detail-light-1920.png"));
    // Reuse existing formal model parameter edit, not an invented pump capability.
    const QString pumpsPath = dir.filePath(QStringLiteral("dual-pump-workbench.hy"));
    eng::check(openCollectionCopy(QStringLiteral("dual-pump-monitoring-canonical.hy"), pumpsPath),
        "ZT111 open real dual pump collection");
    QString pump1, pump2, pressure;
    auto pumpObjects = controller.editingObjectInstances();
    for (const auto& v : pumpObjects) {
        const auto o = v.toMap();
        if (o.value("name").toString() == QStringLiteral("1# 泵")) pump1 = idOf(o);
        if (o.value("name").toString() == QStringLiteral("2# 泵")) pump2 = idOf(o);
    }
    const auto overrides = findById(pumpObjects, pump2).value("parameterValues").toMap();
    if (overrides.size() == 1) pressure = overrides.firstKey();
    const auto originalPump1 = findById(pumpObjects, pump1).value("parameterValues");
    const auto pumpConnections = controller.editingMeasurementConnections();
    eng::check(!pump2.isEmpty() && !pressure.isEmpty()
        && clickItem(window, visibleItem(window->contentItem(), "openObjectWorkspace-" + pump2))
        && activeInstanceSession(window, "industrialObject", pump2, QStringLiteral("2# 泵")),
        "ZT111 actual pump row opens the correct instance");
    auto* pressureField = visibleItem(window->contentItem(), "instanceParameter-" + pressure);
    auto* applyParams = visibleItem(window->contentItem(), "updateInstanceParametersButton");
    eng::check(pressureField && typeText(window, pressureField, QStringLiteral("18")) > 0
        && applyParams && applyParams->isEnabled() && clickItem(window, applyParams),
        "ZT111 edit real 2# pump rated pressure through the single parameter editor");
    eng::check(findById(controller.editingObjectInstances(), pump2).value("parameterValues").toMap().value(pressure).toInt() == 18
        && findById(controller.editingObjectInstances(), pump1).value("parameterValues") == originalPump1
        && controller.editingMeasurementConnections() == pumpConnections,
        "ZT111 2# pump changed only its own design value and no connection identity");
    captureInstanceEvidence(window, QStringLiteral("zt111-dual-pump-parameter-light-1920.png"));
    eng::check(clickItem(window, visibleItem(window->contentItem(), "topbar-save")),
        "ZT111 actual project save");
    QTest::qWait(200);
    ProjectDocumentController pumpReopen;
    eng::check(pumpReopen.beginEditing(pumpReopen.loadProject(pumpsPath))
        && findById(pumpReopen.editingObjectInstances(), pump2).value("parameterValues").toMap().value(pressure).toInt() == 18
        && findById(pumpReopen.editingObjectInstances(), pump1).value("parameterValues") == originalPump1
        && pumpReopen.editingMeasurementConnections() == pumpConnections,
        "ZT111 independent reopen verifies real pump parameter/connection preservation");

    std::printf("AUTOMATION EVENTS manual=%d elapsed=%lldms "
                "(object+role+connection+widget+ref); "
                "reuse=%d elapsed=%lldms (object+role+connection+widget+ref); "
                "recovery=%d elapsed=%lldms (cancel+reopen); conflict=%d excluded; "
                "QTest waits and API setup included; not user efficiency evidence\n",
                manualActions, static_cast<long long>(manualMs),
                reuseActions, static_cast<long long>(reuseMs),
                recoveryActions, static_cast<long long>(recoveryMs),
                conflictChecks);

    std::printf(eng::g_failures == 0 ? "MODEL-REUSE-GUI PASS\n" : "MODEL-REUSE-GUI FAIL (%d)\n",
                eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
