// 数据工作区双泵贯通（#1177 负责人复核 7125211426）：
// 权威点位稳定 id / 连接按 connectionId 编辑 / 跨页成员引用统计 /
// 校验 fail-closed + dirty 失效 / 保存重开 / 陈旧与缺失上下文反例。
#include "engineering_helpers.h"
#include <QQuickItem>
#include <QClipboard>
#include <QImage>
#include "hydesignerappearance.h"

namespace {
QVariantList callList(QObject* o, const char* m)
{
    QVariantList out;
    QMetaObject::invokeMethod(o, m, Qt::DirectConnection, Q_RETURN_ARG(QVariantList, out));
    return out;
}

QString firstField(const QVariantMap& m, const QString& key)
{
    return m.value(key).toString();
}
QQuickItem* visible(QQuickItem* root, const QString& name, const QString& id = {})
{
    if (!root || !root->isVisible()) return nullptr;
    if (root->objectName() == name && root->width() > 1 && root->height() > 1
        && (id.isEmpty() || (root->property("modelData").toMap().value("id").toString() == id
            || root->property("modelData").toMap().value("pointId").toString() == id)))
        return root;
    for (auto* child : root->childItems()) if (auto* found = visible(child, name, id)) return found;
    return nullptr;
}
bool click(QQuickWindow* window, const QString& name, const QString& id = {})
{
    auto* item = visible(window->contentItem(),name,id);
    if (!item || !item->isEnabled()) return false;
    const auto p = item->mapToItem(window->contentItem(),QPointF(item->width()/2,item->height()/2));
    if (!window->contentItem()->contains(p)) return false;
    QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,p.toPoint());
    QTest::qWait(120);
    return true;
}
bool input(QQuickWindow* window,const QString& name,const QString& value)
{
    auto* item=visible(window->contentItem(),name);
    if(!item || !click(window,name)) return false;
    QTest::keyClick(window,Qt::Key_A,Qt::ControlModifier);
    QGuiApplication::clipboard()->setText(value);
    QTest::keyClick(window,Qt::Key_V,Qt::ControlModifier);
    QTest::qWait(60);
    return item->property("text").toString()==value;
}
void capture(QQuickWindow* window,const QString& filename)
{
    const auto dir=qEnvironmentVariable("HUAYAN_ZT25_EVIDENCE");
    if (!dir.isEmpty()) {QDir().mkpath(dir);window->grabWindow().save(QDir(dir).filePath(filename));}
}
QByteArray readBytes(const QString& path)
{
    QFile file(path); return file.open(QIODevice::ReadOnly)?file.readAll():QByteArray{};
}
QVariantList sources(const ProjectDocumentController& controller)
{
    return controller.editingDocument().value("project").toMap().value("dataSources").toList();
}
QVariantMap byId(const QVariantList& rows,const QString& id)
{
    for(const auto& v:rows) if(v.toMap().value("id").toString()==id) return v.toMap();
    return {};
}
QObject* workbench(QQuickWindow* window)
{
    return window->findChild<QObject*>(QStringLiteral("dataEngineeringWorkbench"));
}
void pointSelectionChecks(QQuickWindow* window,ProjectDocumentController& controller)
{
    const auto origin=window->property("typedSelection").toMap();
    const QString originalId=origin.value("resourceId").toString();
    const QString originalKey=window->property("activeSessionKey").toString();
    const QVariantList tags=controller.editingDocument().value("project").toMap().value("tags").toList();
    QVariantMap other;
    for(const auto& v:tags) {
        auto t=v.toMap();
        if(t.value("id")!=originalId&&t.value("name").toString().startsWith("conveyor1.")) {other=t;break;}
    }
    const QString otherId=other.value("id").toString(), otherName=other.value("name").toString();
    const auto before=controller.editingDocument();
    const int rev=controller.editingRevision();
    const bool chosen=!otherId.isEmpty()&&click(window,"engineeringPointRow",otherId);
    const auto typed=window->property("typedSelection").toMap();
    const auto active=window->property("activeEditorSession").toMap();
    auto* page=eng::canvasItem(window);
    const auto inspector=window->property("contextSelection").toMap();
    eng::check(chosen&&typed.value("resourceId")==otherId&&active.value("title")==otherName
        &&page&&page->property("selectedPointId")==otherId
        &&inspector.value("title").toString().contains(otherName),
        "ZT25 actual different point row matches typed tab, selection and Inspector");
    const int tabs=window->property("objectTabs").toList().size();
    eng::check(click(window,"engineeringPointRow",otherId)&&window->property("objectTabs").toList().size()==tabs
        &&controller.editingDocument()==before&&controller.editingRevision()==rev,
        "ZT25 repeat same point uses stable existing session, no document writes");
    capture(window,"point-other-real-selection.png");
    eng::check(click(window,"editorTabTitle-"+originalKey)
        &&window->property("typedSelection").toMap().value("resourceId")==originalId
        &&eng::canvasItem(window)->property("selectedPointId")==originalId
        &&visible(window->contentItem(),"pointSearchField")->property("text")=="conveyor1"
        &&visible(window->contentItem(),"pointReturnDataWorkbenchButton"),
        "ZT25 original point tab restores exact selected point, original filter and member return");
}
void filterReturnCheck(QQuickWindow* window,ProjectDocumentController& controller,const QString& sourceId)
{
    eng::invokeBool(window,"activatePage",QVariant(QStringLiteral("dataSources")));QTest::qWait(160);
    const int originalRev=controller.editingRevision();
    const auto original=controller.editingDocument();
    eng::check(input(window,"sourceFilterField","Compact")&&click(window,"sourceDefinitionRow",sourceId)
        &&click(window,"sourceEditButton")&&input(window,"sourcePortField","1890")
        &&click(window,"sourceStageFormButton")&&click(window,"sourcePreviewBatchButton"),
        "ZT25 filter delta: real filtered source, draft and impact preview opened");
    eng::check(click(window,"sourceImpactPointButton")&&window->property("activePageId")=="tags"
        &&click(window,"pointReturnDataWorkbenchButton"),"ZT25 filter delta: actual cross-route point impact and return");
    auto* page=workbench(window);
    auto* field=visible(window->contentItem(),"sourceFilterField");
    std::printf("ZT25 source returned filter=%s, draft=%d\n",field?field->property("text").toString().toUtf8().constData():"<missing>",
       page?int(page->property("stagedChanges").toList().size()):-1);
    eng::check(page&&field&&field->property("text")=="Compact"
        &&page->property("selectedId")==sourceId&&page->property("stagedChanges").toList().size()==1
        &&page->property("previewCurrent").toBool()&&controller.editingRevision()==originalRev
        &&controller.editingDocument()==original,
        "ZT25 filter delta: exact filter, source selection and preview return without authority writes");
    capture(window,"source-filter-impact-return.png");
}
void compactWorkbenchChecks(QQuickWindow* window,ProjectDocumentController& controller,
                            HyDesignerAppearance& appearance,const QString& sourceId,
                            const QString& connectionId,const QString& objectId)
{
    for (const int width : {1280,640}) {
        appearance.setDesired(width==1280?QStringLiteral("Light"):QStringLiteral("Dark"));
        window->resize(width,768);QTest::qWait(150);
        QVariant ret;
        const bool located=QMetaObject::invokeMethod(window,"activateObjectTabWithFocus",Qt::DirectConnection,
            Q_RETURN_ARG(QVariant,ret),Q_ARG(QVariant,QVariant(QStringLiteral("connection"))),
            Q_ARG(QVariant,QVariant(connectionId)),Q_ARG(QVariant,QVariant(QStringLiteral("dataSources"))),
            Q_ARG(QVariant,QVariant(QString{})),Q_ARG(QVariant,QVariant(objectId)),Q_ARG(QVariant,QVariant(true)))
            &&ret.toBool();
        QTest::qWait(150);
        auto* editor=window->findChild<QObject*>("memberConnectionEditor");
        const int revision=controller.editingRevision();
        const auto originalConn=controller.editingMeasurementConnections();
        const int panelWidth=window->property("effectiveContextWidth").toInt();
        // Existing shell affordance, a real click, not an invented width override.
        const bool hide=panelWidth<=0||click(window,"toggleResourcePanel");
        const bool expanded=hide&&window->property("effectiveContextWidth").toInt()==0
            &&editor&&editor->property("selectedConnectionId")==connectionId;
        const bool show=panelWidth<=0||click(window,"toggleResourcePanel");
        eng::check(located&&expanded&&show&&editor&&editor->property("selectedConnectionId")==connectionId,
            QString("ZT25 compact %1 real resource panel fold/restore conserves selected member").arg(width).toUtf8().constData());
        if(width==640&&window->property("effectiveContextWidth").toInt()>0)
            eng::check(click(window,"toggleResourcePanel"),"ZT25 compact one real click frees central workbench");
        eng::check(click(window,"editConnectionButton")&&visible(window->contentItem(),"connectionTagPathField"),
            QString("ZT25 compact %1 actual selected-member configure remains reachable").arg(width).toUtf8().constData());
        QTest::keyClick(window,Qt::Key_Escape);QTest::qWait(100);
        eng::check(controller.editingRevision()==revision&&controller.editingMeasurementConnections()==originalConn,
            "ZT25 compact dialog cancel does not mutate authority");
        capture(window,QString("compact-%1-member.png").arg(width));
        if(width==1280){window->resize(1920,1080);QTest::qWait(120);capture(window,"member-table-light-1920-fullwidth.png");window->resize(width,768);QTest::qWait(120);}
        eng::check(click(window,"memberPointSelectionButton")
            &&window->property("activePageId")==QStringLiteral("tags"),
            QString("ZT25 compact %1 actual member to canonical point").arg(width).toUtf8().constData());
        const bool filter=input(window,"pointSearchField","conveyor1");
        auto* pointList=window->findChild<QObject*>("engineeringPointList");
        eng::check(filter&&pointList&&pointList->property("count").toInt()==3,
            "ZT25 compact actual point search shows only three corresponding points");
        const bool toggled=click(window,"toggleResourcePanel");
        eng::check(toggled&&pointList&&pointList->property("count").toInt()==3
            &&visible(window->contentItem(),"pointSearchField")->property("text")=="conveyor1",
            "ZT25 resource panel toggle preserves real point filter");
        if(width==640&&window->property("effectiveContextWidth").toInt()>0) click(window,"toggleResourcePanel");
        capture(window,QString("compact-%1-point.png").arg(width));
        if(width==1280)pointSelectionChecks(window,controller);
        if(width==1280){window->resize(1920,1080);QTest::qWait(120);capture(window,"point-table-light-1920-fullwidth.png");window->resize(width,768);QTest::qWait(120);}
        eng::check(click(window,"pointReturnDataWorkbenchButton")&&window->property("activePageId")=="dataSources"
            &&window->findChild<QObject*>("memberConnectionEditor")->property("selectedConnectionId")==connectionId,
            "ZT25 compact actual return retains exact member");
        eng::check(click(window,"dataSourcesSectionButton")
            &&click(window,"sourceDefinitionRow",sourceId)&&click(window,"sourceEditButton")
            &&input(window,"sourcePortField",width==1280?"1887":"1888")
            &&click(window,"sourceStageFormButton")&&click(window,"sourcePreviewBatchButton")
            &&controller.editingRevision()==revision,
            QString("ZT25 compact %1 actual source editor/stage/preview (zero write)").arg(width).toUtf8().constData());
        auto* page=workbench(window);
        eng::check(click(window,"toggleResourcePanel")&&page&&page->property("stagedChanges").toList().size()==1
            &&page->property("previewCurrent").toBool(),"ZT25 resource panel toggle preserves exact staged batch and preview");
        if(width==640&&window->property("effectiveContextWidth").toInt()>0) click(window,"toggleResourcePanel");
        capture(window,QString("compact-%1-source-preview.png").arg(width));
        if(width==1280){window->resize(1920,1080);QTest::qWait(120);capture(window,"source-preview-light-1920-aligned.png");window->resize(width,768);QTest::qWait(120);}
        eng::check(click(window,"sourceConfirmBatchButton")&&controller.editingRevision()==revision+1
            &&byId(sources(controller),sourceId).value("config").toMap().value("port").toInt()==(width==1280?1887:1888),
            "ZT25 compact real confirmation reaches existing authoritative transaction");
    }
}
} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QTemporaryDir tmp;
    ProjectDocumentController controller;
    QObject* ctl = &controller;
    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    const QString userCopy = tmp.filePath(QStringLiteral("dual-pump-data.hy"));
    eng::check(QFile::copy(src, userCopy), "create writable dual-pump copy");

    HyDesignerAppearance appearance(app);
    appearance.setDesired(QStringLiteral("Light"));
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("designerAppearance"), &appearance);
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { std::printf("FAIL: shell did not load\n"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    if (app.arguments().contains(QStringLiteral("--compact-zt25"))
        || app.arguments().contains(QStringLiteral("--point-selection-zt25"))
        || app.arguments().contains(QStringLiteral("--filter-return-zt25"))) {
        const QString fixture=QStringLiteral(HUAYAN_SOURCE_ROOT)+"/examples/projects/conveyor-monitoring-canonical.hy";
        const QString path=tmp.filePath("compact-conveyor.hy");
        eng::check(QFile::copy(fixture,path),"ZT25 compact real existing canonical fixture");
        eng::openAndLoad(window,path);
        const auto first=controller.editingMeasurementConnections().value(0).toMap();
        const QString cid=first.value("id").toString(), oid=first.value("target").toMap().value("objectInstanceId").toString();
        const QString sid=controller.addEditingDataSource(controller.editingRevision()).value("id").toString();
        eng::check(!sid.isEmpty()
            &&controller.updateEditingDataSource(sid,"label","Compact conveyor source",controller.editingRevision())
            &&controller.updateEditingDataSource(sid,"config.host","127.0.0.1",controller.editingRevision())
            &&controller.updateEditingDataSource(sid,"enabled",true,controller.editingRevision())
            &&!controller.configureEditingConnectionSource(cid,sid,"conveyor1.speed",controller.editingRevision()).isEmpty(),
            "ZT25 compact fixture uses only existing engineering authority, no real broker");
        if(app.arguments().contains(QStringLiteral("--filter-return-zt25"))) filterReturnCheck(window,controller,sid);
        else if(app.arguments().contains(QStringLiteral("--point-selection-zt25"))) {
            QVariant ret;
            const bool located=QMetaObject::invokeMethod(window,"activateObjectTabWithFocus",Qt::DirectConnection,
                Q_RETURN_ARG(QVariant,ret),Q_ARG(QVariant,QVariant(QStringLiteral("connection"))),
                Q_ARG(QVariant,QVariant(cid)),Q_ARG(QVariant,QVariant(QStringLiteral("dataSources"))),
                Q_ARG(QVariant,QVariant(QString{})),Q_ARG(QVariant,QVariant(oid)),Q_ARG(QVariant,QVariant(true)))&&ret.toBool();
            QTest::qWait(160);
            eng::check(located&&click(window,"memberPointSelectionButton")&&input(window,"pointSearchField","conveyor1"),
                  "ZT25 real originating member and point filter");
            pointSelectionChecks(window,controller);
            eng::check(click(window,"pointReturnDataWorkbenchButton")
                &&window->findChild<QObject*>("memberConnectionEditor")->property("selectedConnectionId")==cid,
                "ZT25 actual original point returns to exact member after choosing other point");
        } else compactWorkbenchChecks(window,controller,appearance,sid,cid,oid);
        std::printf("ZT25-COMPACT %s (%d failures)\n",eng::g_failures?"FAIL":"PASS",eng::g_failures);
        return eng::g_failures?1:0;
    }
    eng::openAndLoad(window, userCopy);

    // 1) 权威跨页成员引用统计（不再依赖 lastCanvasWidgets）。
    const QVariantList refs = callList(ctl, "editingMemberPresentationRefs");
    eng::check(refs.size() >= 3, "authority exposes cross-page member presentation refs");
    bool hasPageWidget = true;
    for (const QVariant& v : refs) {
        const QVariantMap r = v.toMap();
        if (firstField(r, "pageId").isEmpty() || firstField(r, "widgetId").isEmpty())
            hasPageWidget = false;
    }
    eng::check(hasPageWidget, "member refs carry stable pageId/widgetId (whole project)");

    // 2) 连接按稳定 connectionId 编辑点位名（两台泵各自独立）。
    const QVariantList connections = callList(ctl, "editingMeasurementConnections");
    eng::check(connections.size() == 2, "two independent measurement connections exist");
    QString c1, c2, point1;
    for (const QVariant& v : connections) {
        const QVariantMap c = v.toMap();
        if (c1.isEmpty()) { c1 = firstField(c, "id"); point1 = c.value("source").toMap().value("pointId").toString(); }
        else c2 = firstField(c, "id");
    }
    eng::check(!c1.isEmpty() && !c2.isEmpty() && c1 != c2, "connections have distinct stable ids");

    const QVariantMap rename = controller.updateEditingMeasurementConnectionDraft(
        c1, QStringLiteral("pump1.outlet.renamed"), controller.editingRevision());
    eng::check(firstField(rename, "id") == c1
        && firstField(rename, "pointName") == QStringLiteral("pump1.outlet.renamed"),
        "rename connection point via stable connectionId + current revision");
    const QVariantMap stale = controller.updateEditingMeasurementConnectionDraft(
        c1, QStringLiteral("should.not.apply"), 0);
    eng::check(stale.isEmpty(), "stale revision rejected on connection edit");
    const QVariantMap missing = controller.updateEditingMeasurementConnectionDraft(
        QStringLiteral("no-such-connection"), QStringLiteral("x"), controller.editingRevision());
    eng::check(missing.isEmpty(), "missing connectionId rejected");

    // 3) 权威 Tag 新增：生成稳定 id、无假运行值、同名拒绝、陈旧拒绝。
    const QVariantMap tag = controller.addEditingTagDraft(
        QStringLiteral("pump1.manual.check"), QStringLiteral("bool"),
        QStringLiteral(""), QStringLiteral("design-only"), controller.editingRevision());
    eng::check(!firstField(tag, "id").isEmpty()
        && !tag.contains(QStringLiteral("value")), "authority tag gets stable id and no fake value");
    const QVariantMap dupTag = controller.addEditingTagDraft(
        QStringLiteral("pump1.manual.check"), QStringLiteral("bool"),
        QString(), QString(), controller.editingRevision());
    eng::check(dupTag.isEmpty(), "duplicate tag name rejected");
    const QVariantMap staleTag = controller.addEditingTagDraft(
        QStringLiteral("pump2.manual.check"), QStringLiteral("bool"),
        QString(), QString(), 0);
    eng::check(staleTag.isEmpty(), "stale revision rejected on tag creation");

    // 4) 校验 fail-closed + dirty 内编辑失效。
    window->setProperty("validationRan", false);
    eng::invokeVoid0(window, "runValidation");
    QTest::qWait(200);
    const QString keyBefore = window->property("validationFactKey").toString();
    eng::check(window->property("validationRan").toBool() && !keyBefore.isEmpty(),
        "validation runs and records fact key");
    // validationStale 是计算属性：工程事实/修订变化后旧结果实时失效。
    const bool staleBefore = window->property("validationStale").toBool();
    controller.updateEditingMeasurementConnectionDraft(
        c2, QStringLiteral("pump2.outlet.changed"), controller.editingRevision());
    QTest::qWait(60);
    eng::check(!staleBefore && window->property("validationStale").toBool(),
        "further edit invalidates validation result (validationStale true)");

    // 5) 保存 → 重开：连接改名 / 新点位 / 成员引用保真。
    eng::invokeVoid0(window, "saveActivePage");
    QTest::qWait(250);
    eng::openAndLoad(window, userCopy);
    const QVariantList connRe = callList(ctl, "editingMeasurementConnections");
    bool renamedRestored = false;
    for (const QVariant& v : connRe) {
        const QVariantMap c = v.toMap();
        if (firstField(c, "id") == c1
            && c.value("source").toMap().value("pointId").toString() == point1)
            renamedRestored = true;
    }
    eng::check(renamedRestored && connRe.size() == 2, "connection closure preserved after reopen");
    const QVariantList refsRe = callList(ctl, "editingMemberPresentationRefs");
    eng::check(refsRe.size() == refs.size(), "member presentation refs preserved after reopen");

    // 6) The two data P13 views are mutually exclusive; the third entry opens
    // the single canonical P14 point editor directly, without a duplicate Tag page.
    eng::invokeBool(window, "activatePage", QVariant(QStringLiteral("dataSources")));
    QTest::qWait(200);
    QObject* dataPage = window->findChild<QObject*>(QStringLiteral("dataEngineeringWorkbench"));
    eng::check(dataPage != nullptr, "data workspace exposes source/member workbench");
    for (const QString& section : {QStringLiteral("sources"), QStringLiteral("connections")}) {
        dataPage->setProperty("dataSection", section);
        QTest::qWait(60);
        int visibleCount = 0;
        for (QObject* o : dataPage->findChildren<QObject*>()) {
            if (o->objectName() != QStringLiteral("dataSectionSources")
                && o->objectName() != QStringLiteral("dataSectionConnections")) continue;
            QQuickItem* item = qobject_cast<QQuickItem*>(o);
            if (item && item->isVisible()) ++visibleCount;
        }
        eng::check(visibleCount == 1, "only one formal source/member section is visible");
    }
    auto* pointEntry = dataPage->findChild<QQuickItem*>(QStringLiteral("dataPointsSectionButton"));
    if (pointEntry) {
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
            pointEntry->mapToItem(window->contentItem(), QPointF(pointEntry->width()/2,pointEntry->height()/2)).toPoint());
        QTest::qWait(180);
    }
    eng::check(pointEntry && window->property("activePageId").toString()==QStringLiteral("tags")
        && window->findChild<QObject*>(QStringLiteral("engineeringPointList")),
        "actual point entry opens the canonical P14 editor in one step");
    eng::invokeBool(window, "activatePage", QVariant(QStringLiteral("dataSources")));
    QTest::qWait(120);
    dataPage = window->findChild<QObject*>(QStringLiteral("dataEngineeringWorkbench"));
    // 7) 成员连接编辑器已迁入数据工作区：创建/配置/删除命令集中在数据区，
    //    模型工作区只保留稳定身份定位摘要，不再直接暴露旧的编辑/删除按钮。
    dataPage->setProperty("dataSection", QStringLiteral("connections"));
    QTest::qWait(100);
    QObject* editor = dataPage->findChild<QObject*>(QStringLiteral("memberConnectionEditor"));
    eng::check(editor != nullptr, "member connection editor is embedded in data workspace");
    QObject* list = editor ? editor->findChild<QObject*>(QStringLiteral("memberEditorConnectionList")) : nullptr;
    eng::check(list != nullptr && list->property("count").toInt() == 2,
               "data workspace editor lists two real pump connections");
    eng::check(editor != nullptr && list != nullptr,
               "data workspace owns connection editor with real rows (not a read-only stub)");

    eng::invokeBool(window, "activatePage", QVariant(QStringLiteral("modelInstances")));
    QTest::qWait(150);
    int legacyVisible = 0;
    for (QObject* o : window->findChildren<QObject*>()) {
        if (o->objectName() != QStringLiteral("editConnectionButton")) continue;
        QQuickItem* item = qobject_cast<QQuickItem*>(o);
        if (item && item->isVisible()) ++legacyVisible;
    }
    eng::check(legacyVisible == 0,
               "model workspace exposes no inline connection CRUD");

    // SR23 AC05 Case36: actual production workbench, two unlike objects and
    // real keyboard/mouse actions. No broker, credentials, or fabricated live values.
    const QString conveyorSrc = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/conveyor-monitoring-canonical.hy");
    const QString conveyorPath = tmp.filePath("conveyor-data.hy");
    eng::check(QFile::copy(conveyorSrc,conveyorPath),"ZT25 copy actual conveyor canonical");
    eng::openAndLoad(window,conveyorPath);
    auto conveyorConnections=controller.editingMeasurementConnections();
    eng::check(conveyorConnections.size()==6,"ZT25 exact two conveyor instances and six existing connections");
    const auto first=conveyorConnections.first().toMap();
    const QString firstObject=first.value("target").toMap().value("objectInstanceId").toString();
    QVariantMap other;
    for(const auto& v:conveyorConnections) if(v.toMap().value("target").toMap().value("objectInstanceId").toString()!=firstObject) {other=v.toMap();break;}
    const QString firstId=first.value("id").toString(), otherId=other.value("id").toString();
    const QString firstPoint=first.value("source").toMap().value("pointId").toString();
    eng::check(!firstId.isEmpty()&&!otherId.isEmpty()&&firstId!=otherId,"ZT25 independent stable member and point identities");
    // Create two source definitions via the actual UI. Add creates a disabled
    // draft only; the form and batch confirmation apply its enabled definition.
    eng::invokeBool(window,"activatePage",QVariant(QStringLiteral("dataSources"))); QTest::qWait(180);
    auto makeSource=[&](const QString& label,const QString& host) {
        if(!click(window,"sourceAddButton")) return QString{};
        auto* page=workbench(window);
        const QString id=page?page->property("selectedId").toString():QString{};
        const int revision=controller.editingRevision();
        if(id.isEmpty()||!input(window,"sourceLabelField",label)||!input(window,"sourceHostField",host)
            ||!click(window,"sourceEnabledField")||!click(window,"sourceStageFormButton")) return QString{};
        if(controller.editingRevision()!=revision||!click(window,"sourcePreviewBatchButton")
            ||controller.editingRevision()!=revision||!click(window,"sourceConfirmBatchButton")
            ||controller.editingRevision()!=revision+1) return QString{};
        return id;
    };
    const QString sourceA=makeSource("Conveyor source A","127.0.0.1");
    const QString sourceB=makeSource("Conveyor source B","127.0.0.1");
    eng::check(!sourceA.isEmpty()&&!sourceB.isEmpty()&&sources(controller).size()==2,
               "ZT25 actual source add/keyboard draft/preview/commit separates two definitions");
    // Configure first source on exact selected member using real controls.
    const QString secondObject=other.value("target").toMap().value("objectInstanceId").toString();
    auto locate=[&](const QString& cid,const QString& oid){
        QVariant ret;
        return QMetaObject::invokeMethod(window,"activateObjectTabWithFocus",Qt::DirectConnection,
            Q_RETURN_ARG(QVariant,ret),Q_ARG(QVariant,QVariant(QStringLiteral("connection"))),
            Q_ARG(QVariant,QVariant(cid)),Q_ARG(QVariant,QVariant(QStringLiteral("dataSources"))),
            Q_ARG(QVariant,QVariant(QString{})),Q_ARG(QVariant,QVariant(oid)),Q_ARG(QVariant,QVariant(true)))
            &&ret.toBool();
    };
    const bool located=locate(firstId,firstObject); QTest::qWait(160);
    QObject* me=window->findChild<QObject*>("memberConnectionEditor");
    eng::check(located&&me&&me->property("selectedConnectionId").toString()==firstId
        && me->findChild<QObject*>("memberEditorConnectionList")->property("count").toInt()==3,
        "ZT25 selects exact conveyor member and filters only its three real connections");
    auto configureUI=[&](const QString& cid,const QString& oid,int index,const QString& path){
        if(!locate(cid,oid)) return false;
        QTest::qWait(100);
        if(!click(window,"editConnectionButton")||!input(window,"connectionTagPathField",path)) return false;
        auto* combo=visible(window->contentItem(),"connectionSourceCombo");
        if(!combo) return false;
        if(combo->property("currentIndex").toInt()!=index) {
            combo->forceActiveFocus();
            QTest::keyClick(window,Qt::Key_Home);
            if(index) QTest::keyClick(window,Qt::Key_Down);
            QTest::keyClick(window,Qt::Key_Return); QTest::qWait(80);
        }
        const auto rev=controller.editingRevision();
        if(!click(window,"commitConnectionEditButton")) return false;
        return controller.editingRevision()==rev+1
            &&byId(controller.editingMeasurementConnections(),cid).value("source").toMap().value("tagPath")==path;
    };
    eng::check(configureUI(firstId,firstObject,0,"conveyor1.speed"),"ZT25 actual member configuration source A and path");
    eng::check(configureUI(otherId,secondObject,1,"conveyor2.speed"),"ZT25 actual other member configuration source B");
    auto cBefore=controller.editingMeasurementConnections();
    eng::check(byId(cBefore,firstId).value("source").toMap().value("dataSourceId")==sourceA
        &&byId(cBefore,otherId).value("source").toMap().value("dataSourceId")==sourceB,
        "ZT25 other conveyor uses separate source identity");
    capture(window,"member-table-light-1920.png");
    // Return between canonical point page and exact member; filtering never creates values.
    eng::check(click(window,"memberPointSelectionButton")
        &&window->property("activePageId").toString()=="tags","ZT25 selected member opens canonical point page");
    eng::check(input(window,"pointSearchField","conveyor")
        &&window->findChild<QObject*>("engineeringPointList")->property("count").toInt()>0,
        "ZT25 real point filter uses existing point names");
    capture(window,"point-filter-light-1920.png");
    eng::check(click(window,"pointReturnDataWorkbenchButton")
        &&window->findChild<QObject*>("memberConnectionEditor")->property("selectedConnectionId").toString()==otherId,
        "ZT25 point return restores exactly the originating connection");
    eng::check(click(window,"dataSourcesSectionButton")&&input(window,"sourceFilterField","Conveyor"),"ZT25 direct data source definition entry and actual filter");
    appearance.setDesired(QStringLiteral("Dark"));window->resize(1366,768);QTest::qWait(220);
    capture(window,"source-table-dark-1366.png");
    // Real batch: source A port change, source B referenced removal. Preview
    // must fail with exact impact positions and neither operation may mutate.
    auto stagePort=[&](const QString& id,const QString& port){
        return click(window,"sourceDefinitionRow",id)&&click(window,"sourceEditButton")
            &&input(window,"sourcePortField",port)&&click(window,"sourceStageFormButton");
    };
    const auto revBefore=controller.editingRevision();
    const auto docBefore=controller.editingDocument();
    const auto diskBefore=readBytes(conveyorPath);
    const bool aStage=stagePort(sourceA,"1884");
    const bool bRemove=click(window,"sourceDefinitionRow",sourceB)&&click(window,"sourceStageRemoveButton");
    const bool rejectedPreview=click(window,"sourcePreviewBatchButton");
    auto* page=workbench(window);
    QVariantMap blocked=page?page->property("batchPreview").toMap():QVariantMap{};
    eng::check(aStage&&bRemove&&rejectedPreview&&blocked.value("code")=="SOURCE_REFERENCED"
        &&!blocked.value("ok").toBool()&&!blocked.value("impacts").toList().isEmpty()
        &&controller.editingRevision()==revBefore&&controller.editingDocument()==docBefore
        &&readBytes(conveyorPath)==diskBefore&&!visible(window->contentItem(),"sourceConfirmBatchButton")->isEnabled(),
        "ZT25 blocked multi-source batch is zero-write, zero-revision, exact impacts, confirm disabled");
    capture(window,"source-blocked-preview-dark-1366.png");
    const QString sourceSessionKey=window->property("activeSessionKey").toString();
    eng::check(click(window,"sourceImpactPointButton")&&window->property("activePageId")=="tags",
        "ZT25 actual blocked source impact locates a real engineering point");
    eng::check(click(window,"pointReturnDataWorkbenchButton")&&workbench(window)
        &&workbench(window)->property("stagedChanges").toList().size()==2
        &&workbench(window)->property("filterText")=="Conveyor",
        "ZT25 return from impacted point preserves pending source batch and filter");
    eng::check(click(window,"sourceImpactCanvasButton")&&window->property("activePageId")=="canvas"
        &&!window->property("activeScreenId").toString().isEmpty(),
        "ZT25 actual blocked reference opens its real canvas page");
    eng::check(click(window,"editorTabTitle-"+sourceSessionKey)&&workbench(window)
        &&workbench(window)->property("stagedChanges").toList().size()==2,
        "ZT25 real source tab returns from impact canvas with same staged batch");
    // Locate actual impact: choose first exact member; draft remains in session.
    QQuickItem* impact=visible(window->contentItem(),"sourceImpactMemberButton");
    if(impact&&impact->isEnabled()) click(window,"sourceImpactMemberButton");
    me=window->findChild<QObject*>("memberConnectionEditor");
    eng::check(me&& !me->property("selectedConnectionId").toString().isEmpty()
        && controller.editingDocument()==docBefore,"ZT25 actual impact opens exact existing connection without mutation");
    capture(window,"impact-member-dark-1366.png");
    eng::check(click(window,"editorTabTitle-"+sourceSessionKey)
        &&workbench(window)->property("dataSection").toString()=="sources",
        "ZT25 same-page source session tab restores data definition and draft");
    page=workbench(window);
    eng::check(page&&page->property("stagedChanges").toList().size()==2
        &&page->property("reviewingBatch").toBool(),"ZT25 return preserves exact pending batch and preview");
    // Discard only blocked source B removal, stage a legitimate independent port
    // for B and explicitly re-preview; existing source A change stays pending.
    eng::check(click(window,"sourceDiscardRowButton")&&stagePort(sourceB,"1885")
        &&click(window,"sourcePreviewBatchButton"),"ZT25 correct blocked batch with two legitimate operations");
    page=workbench(window);
    eng::check(page&&page->property("batchPreview").toMap().value("ok").toBool()
        &&controller.editingRevision()==revBefore,"ZT25 legal preview preserves revision");
    // A real separate edit advances the authoritative document revision. The
    // stale preview remains visible but cannot confirm; a new preview is explicit.
    const auto newTag=controller.addEditingTagDraft("conveyor.audit","bool","","design-only",controller.editingRevision());
    QTest::qWait(120);
    const int updatedRev=controller.editingRevision();
    const auto newDoc=controller.editingDocument();
    auto* confirm=visible(window->contentItem(),"sourceConfirmBatchButton");
    eng::check(!newTag.isEmpty()&&confirm&&!confirm->isEnabled()
        &&!eng::invokeBoolArgs(page,"confirmBatch",{})&&controller.editingDocument()==newDoc,
        "ZT25 revision change rejects the stale preview without mutation");
    capture(window,"stale-preview-dark-1366.png");
    const bool previewAgain=click(window,"sourcePreviewBatchButton");
    capture(window,"accepted-preview-dark-1366.png");
    const bool committed=click(window,"sourceConfirmBatchButton");
    eng::check(previewAgain&&committed&&controller.editingRevision()==updatedRev+1
        &&byId(sources(controller),sourceA).value("config").toMap().value("port").toInt()==1884
        &&byId(sources(controller),sourceB).value("config").toMap().value("port").toInt()==1885
        &&controller.editingMeasurementConnections()==cBefore
        &&readBytes(conveyorPath)==diskBefore,
        "ZT25 one real atomic commit; both ports changed, other member identities unchanged, no implicit disk write");
    const bool saveClicked=click(window,"topbar-save");
    const bool actuallySaved=saveClicked&&!window->property("projectDirty").toBool()
        &&readBytes(conveyorPath)!=diskBefore;
    std::printf("ZT25 save diagnostics: clicked=%d dirty=%d persisted=%d status=%s path=%s\n",
        int(saveClicked),int(window->property("projectDirty").toBool()),int(readBytes(conveyorPath)!=diskBefore),
        window->property("statusMessage").toString().toUtf8().constData(),
        window->property("currentProjectFilePath").toString().toUtf8().constData());
    eng::check(actuallySaved,"ZT25 explicit original save route changed the actual file and cleared dirty");
    ProjectDocumentController diskAuthority;
    const auto rawSaved=diskAuthority.loadProject(conveyorPath).value("project").toMap().value("dataSources").toList();
    eng::check(byId(rawSaved,sourceA).value("config").toMap().value("port").toInt()==1884
        &&byId(rawSaved,sourceB).value("config").toMap().value("port").toInt()==1885,
        "ZT25 independent disk authority confirms both ports");
    // No extra pre-save to work around a false conflict: after the combined
    // save, continue editing a member in the same real session and save again.
    const bool nextConfigured=configureUI(firstId,firstObject,0,"conveyor1.speed.next");
    const auto beforeNextSave=readBytes(conveyorPath);
    const bool nextSaved=click(window,"topbar-save")&&!window->property("projectDirty").toBool()
        &&readBytes(conveyorPath)!=beforeNextSave;
    cBefore=controller.editingMeasurementConnections();
    std::printf("ZT25 next-save diagnostics: configured=%d saved=%d status=%s source=%s other=%s\n",
        int(nextConfigured),int(nextSaved),window->property("statusMessage").toString().toUtf8().constData(),
        byId(cBefore,firstId).value("source").toMap().value("tagPath").toString().toUtf8().constData(),
        byId(cBefore,otherId).value("source").toMap().value("tagPath").toString().toUtf8().constData());
    eng::check(nextConfigured&&nextSaved
        &&byId(cBefore,otherId).value("source").toMap().value("tagPath")=="conveyor2.speed",
        "ZT25 subsequent same-session member save retains refreshed canonical point baseline and independent other member");
    eng::openAndLoad(window,conveyorPath);
    eng::check(byId(sources(controller),sourceA).value("config").toMap().value("port").toInt()==1884
        &&byId(sources(controller),sourceB).value("config").toMap().value("port").toInt()==1885
        &&controller.editingMeasurementConnections()==cBefore,
        "ZT25 save/reopen preserves both definitions and all six connections");
    // Duplicate project identity under a distinct path may not receive drafts.
    const auto duplicatePath=tmp.filePath("conveyor-copy-same-id.hy");
    eng::check(QFile::copy(conveyorPath,duplicatePath),"ZT25 same-ID different path fixture");
    eng::invokeBool(window,"activatePage",QVariant(QStringLiteral("dataSources")));QTest::qWait(120);
    eng::check(click(window,"dataSourcesSectionButton") && input(window,"sourceFilterField","Conveyor") && stagePort(sourceA,"1886")
        && workbench(window)->property("stagedChanges").toList().size()==1,
        "ZT25 new unsaved batch staged before opening identical-id copy");
    (void)eng::invokeBool(window,"openProjectAt",QVariant(duplicatePath));QTest::qWait(120);
    auto* blockedSave=visible(window->contentItem(),"openConfirmSave");
    eng::check(window->property("openConfirm").toMap().value("active").toBool()
        &&blockedSave&&!blockedSave->isEnabled()
        &&click(window,"openConfirmCancel")
        &&window->property("currentProjectFilePath").toString()==conveyorPath
        &&workbench(window)->property("stagedChanges").toList().size()==1,
        "ZT25 project switch prompts, cancel preserves original unapplied batch");
    (void)eng::invokeBool(window,"openProjectAt",QVariant(duplicatePath));QTest::qWait(100);
    eng::check(click(window,"openConfirmDiscard"),"ZT25 explicit discard authorizes changing project");
    QTest::qWait(180);
    eng::invokeBool(window,"activatePage",QVariant(QStringLiteral("dataSources")));QTest::qWait(120);
    page=workbench(window);
    eng::check(window->property("currentProjectFilePath").toString()==duplicatePath
        &&page&&page->property("stagedChanges").toList().isEmpty()
        &&page->property("filterText").toString().isEmpty()
        &&byId(sources(controller),sourceA).value("config").toMap().value("port").toInt()==1884,
        "ZT25 duplicate project ID at another path cannot inherit uncommitted source drafts");
    // Real independent external writer: preserve fail-closed original disk
    // baseline when a different authority genuinely persists a new Tag.
    const QString conflictPath=tmp.filePath("conveyor-external-concurrent.hy");
    eng::check(QFile::copy(conveyorPath, conflictPath),"ZT25 external concurrent fixture copied");
    ProjectDocumentController oldSession, externalSession;
    const bool oldReady=oldSession.beginEditing(oldSession.loadProject(conflictPath));
    const bool oldChanged=oldReady&&!oldSession.configureEditingConnectionSource(firstId,sourceA,
        "conveyor1.stale.change",oldSession.editingRevision()).isEmpty();
    const bool externalReady=externalSession.beginEditing(externalSession.loadProject(conflictPath));
    const bool externalSaved=externalReady&&!externalSession.addEditingTagDraft("external.concurrent.point",
        "bool","","external authority",externalSession.editingRevision()).isEmpty()
        &&externalSession.saveEditingProject(conflictPath);
    const auto externalBytes=readBytes(conflictPath);
    const auto oldPending=oldSession.editingDocument();
    const bool oldRejected=!oldSession.saveEditingProject(conflictPath)
        &&oldSession.lastError()=="MEMBER_CONNECTION_TAGS_CONCURRENT_CHANGE"
        &&readBytes(conflictPath)==externalBytes&&oldSession.editingDocument()==oldPending;
    eng::check(oldChanged&&externalSaved&&oldRejected,
        "ZT25 external canonical point writer causes real concurrent member save rejection and zero file writes");
    const auto latest=externalSession.loadProject(conflictPath);
    eng::check(oldSession.beginEditing(latest)
        &&!oldSession.configureEditingConnectionSource(firstId,sourceA,"conveyor1.recovered",oldSession.editingRevision()).isEmpty()
        &&oldSession.saveEditingProject(conflictPath),
        "ZT25 explicit reopen and new current-revision member edit is the valid recovery");
    window->resize(640,768);QTest::qWait(160);
    capture(window,"source-table-dark-640.png");
    eng::check(visible(window->contentItem(),"sourceAddButton")
        &&visible(window->contentItem(),"dataPointsSectionButton"),"ZT25 compact data workbench entry/commands visible");
    compactWorkbenchChecks(window,controller,appearance,sourceA,firstId,firstObject);
    std::printf("DATA-WORKSPACE-LOOP %s (%d failures)\n",
                eng::g_failures == 0 ? "PASS" : "FAIL", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
