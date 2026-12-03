// S3 真实 GUI 证据：隔离 Qt 窗口中点击「复用同型对象」，保存→独立 Controller 重开。
// 工程模型由 Controller 夹具构造；复用动作、保存与读回必须由真实控件/权威链完成。
#include "engineering_helpers.h"

#include <QGuiApplication>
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
    QString sourceId, memberId, feedbackId, appId, roleId, sourceConnectionId;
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

    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { eng::check(false, "production shell loaded"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    eng::openAndLoad(window, path);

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

    const int before = controller.editingObjectInstances().size();
    revision = controller.editingRevision();
    eng::check(clickItem(window, reuseButton), "S3 reuse button opens configuration");
    QTest::qWait(280);
    auto* nameField = visibleItem(window->contentItem(), QStringLiteral("reuseNameField"));
    eng::check(nameField && nameField->isVisible(), "reuse configuration exposes an editable name");
    auto* parameterField = visibleItem(window->contentItem(),
        QStringLiteral("reuseParameter-") + memberId);
    eng::check(parameterField && parameterField->isVisible(),
        "reuse configuration exposes an editable configurable parameter");
    auto* reuseHost = window->findChild<QObject*>(QStringLiteral("pageHost"));
    QObject* reusePage = reuseHost ? reuseHost->property("item").value<QObject*>() : nullptr;
    if (parameterField && parameterField->isVisible() && reusePage) {
        QVariantMap inputs = reusePage->property("reuseParameterInputs").toMap();
        inputs.insert(memberId, QVariant(91.5));
        reusePage->setProperty("reuseParameterInputs", QVariant::fromValue(inputs));
        QTest::qWait(100);
    }
    auto* cancelButton = visibleItem(window->contentItem(), QStringLiteral("cancelReuseButton"));
    eng::check(cancelButton && clickItem(window, cancelButton), "cancel reuse clicked by real pointer");
    eng::check(controller.editingObjectInstances().size() == before
            && controller.editingRevision() == revision,
        "cancel leaves the editing authority unchanged");
    eng::check(clickItem(window, reuseButton), "reuse configuration reopened");
    QTest::qWait(280);
    auto* parameterFieldAgain = visibleItem(window->contentItem(),
        QStringLiteral("reuseParameter-") + memberId);
    if (parameterFieldAgain && parameterFieldAgain->isVisible() && reusePage) {
        QVariantMap inputsAgain = reusePage->property("reuseParameterInputs").toMap();
        inputsAgain.insert(memberId, QVariant(91.5));
        reusePage->setProperty("reuseParameterInputs", QVariant::fromValue(inputsAgain));
        QTest::qWait(100);
    }
    auto* confirmButton = visibleItem(window->contentItem(), QStringLiteral("confirmReuseButton"));
    eng::check(confirmButton && clickItem(window, confirmButton), "confirm reuse clicked by real pointer");
    QTest::qWait(350);
    const QVariantList after = controller.editingObjectInstances();
    eng::check(after.size() == before + 1, "GUI confirm creates exactly one independent object");
    if (after.size() != before + 1) return 1;
    QString newId;
    for (const QVariant& v : after) {
        const QVariantMap o = v.toMap();
        if (idOf(o) != sourceId) newId = idOf(o);
    }
    const QVariantMap created = findById(after, newId);
    eng::check(created.value(QStringLiteral("parameterValues")).toMap()
            .value(memberId).toDouble() == 91.5
        && findById(after, sourceId).value(QStringLiteral("parameterValues")).toMap()
            .value(memberId).toDouble() == 42.5
        && created.value(QStringLiteral("typeRef")).toMap()
            == findById(after, sourceId).value(QStringLiteral("typeRef")).toMap(),
        "GUI reuse applies the edited parameter without changing the source");

    auto* save = visibleItem(window->contentItem(), QStringLiteral("topbar-save"));
    eng::check(save && clickItem(window, save), "actual top-bar save clicked after GUI reuse");
    QTest::qWait(250);

    ProjectDocumentController reopened;
    const QVariantMap doc = reopened.loadProject(path);
    eng::check(reopened.beginEditing(doc), "independent Controller reopens saved GUI reuse");
    eng::check(reopened.editingObjectInstances().size() == before + 1
        && findById(reopened.editingObjectInstances(), newId).value(QStringLiteral("parameterValues"))
            .toMap().value(memberId).toDouble() == 91.5,
        "GUI reuse edited parameter survives complete save + reopen");
    const QVariantList connections = reopened.editingMeasurementConnections();
    QString newConnectionId;
    for (const QVariant& v : connections) {
        const QVariantMap c = v.toMap();
        if (idOf(c) == sourceConnectionId) continue;
        if (c.value(QStringLiteral("target")).toMap()
                .value(QStringLiteral("objectInstanceId")).toString() == newId)
            newConnectionId = idOf(c);
    }
    eng::check(connections.size() == 2 && !newConnectionId.isEmpty(),
        "GUI reuse creates an independent member connection targeting the new object");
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

    std::printf(eng::g_failures == 0 ? "MODEL-REUSE-GUI PASS\n" : "MODEL-REUSE-GUI FAIL (%d)\n",
                eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
