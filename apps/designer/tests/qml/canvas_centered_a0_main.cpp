// #132: actual R4 A0 feature shell, real Controller, true Qt pointer input.
// No legacy-shell UX tests or save/reopen acceptance are part of this slice.
#include "engineering_helpers.h"
#include <QJSValue>
#include <QQuickItem>
#include <QSignalSpy>
#include <QImageReader>
#include <QImage>
#include "hydesignerappearance.h"

namespace {
QVariant normalize(const QVariant& value)
{
    return value.metaType() == QMetaType::fromType<QJSValue>()
        ? value.value<QJSValue>().toVariant() : value;
}
QVariant call(QObject* object, const char* method, const QVariantList& args = {})
{
    QVariant result;
    bool ok = false;
    if (args.size() == 0)
        ok = QMetaObject::invokeMethod(object, method, Q_RETURN_ARG(QVariant, result));
    else if (args.size() == 1)
        ok = QMetaObject::invokeMethod(object, method, Q_RETURN_ARG(QVariant, result),
                                      Q_ARG(QVariant, args[0]));
    else if (args.size() == 3)
        ok = QMetaObject::invokeMethod(object, method, Q_RETURN_ARG(QVariant, result),
                                      Q_ARG(QVariant, args[0]), Q_ARG(QVariant, args[1]),
                                      Q_ARG(QVariant, args[2]));
    eng::check(ok, method);
    return normalize(result);
}
QVariantList pages(const ProjectDocumentController& c)
{
    return c.editingDocument().value("project").toMap().value("pages").toList();
}
QVariantMap itemOf(const ProjectDocumentController& c, const QString& pageId, const QString& itemId)
{
    for (const auto& p : pages(c)) {
        auto page = p.toMap();
        if (page.value("id").toString() != pageId) continue;
        for (const auto& v : page.value("items").toList()) {
            auto item = v.toMap();
            if (item.value("id").toString() == itemId) return item;
        }
    }
    return {};
}
QVariant token(QObject* context)
{
    return call(context, "beginPosition");
}
bool commit(QObject* context, const QVariant& op, double x, double y)
{
    return call(context, "commitPosition", {op, x, y}).toBool();
}
QVariantMap selection(QObject* context)
{
    return normalize(context->property("selection")).toMap();
}
void choose(QObject* context, const QStringList& ids)
{
    QVariantList list;
    for (const auto& id : ids) list.append(id);
    call(context, "select", {QVariant(list)});
}
QQuickItem* findItem(QQuickItem* parent, const QString& name)
{
    if (!parent) return nullptr;
    if (parent->objectName() == name) return parent;
    for (auto* child : parent->childItems())
        if (auto* found = findItem(child, name)) return found;
    return nullptr;
}
bool click(QQuickWindow* window, const QString& name)
{
    auto* item = findItem(window->contentItem(), name);
    if (!item || !item->isVisible() || !item->isEnabled()) return false;
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                      item->mapToItem(window->contentItem(), {item->width()/2, item->height()/2}).toPoint());
    QTest::qWait(80);
    return true;
}
QVariantMap identityPart(QQuickItem* inspector, const char* part)
{
    return normalize(inspector->property("identity")).toMap().value(part).toMap();
}
void testIdentity(QQuickWindow* window, QObject* context, QQuickItem* inspector, ProjectDocumentController& controller)
{
    const auto dualId = context->property("activePageId").toString();
    const auto dualBefore = controller.editingDocument();
    const int dualRev = controller.editingRevision();
    const auto pump = itemOf(controller, dualId, "pump-02");
    // Standard build-tree bootstrap may have no full catalog package. That
    // must stay unresolved, not falsely report matching installed versions.
    const auto catalog = controller.assetCatalog().value("components").toList();
    bool hasConveyor=false, hasPump=false;
    for (const auto& v : catalog) {
        const auto a=v.toMap();
        if(a.value("id")=="component.industrial.belt-conveyor" && a.value("version")=="0.1.0" && !a.value("propertySchema").toList().isEmpty()) hasConveyor=true;
        if(a.value("id")=="component.industrial.pump" && !a.value("propertySchema").toList().isEmpty()) hasPump=true;
    }
    choose(context,{"pump-02"}); QTest::qWait(50);
    auto member = identityPart(inspector,"member");
    auto asset = identityPart(inspector,"asset");
    eng::check(identityPart(inspector,"explicit").value("state")=="unspecified"
               && asset.value("label").toString().contains("component.industrial.pump")
               && asset.value("label").toString().contains(QString::fromUtf8("版本未锁定"))
               && member.value("count").toInt()==1,
               "A1 real pump graphic member reference, explicit object and unpinned asset distinguished");
    if(hasPump) eng::check(member.value("state")=="single-owner" && member.value("label").toString().contains(QString::fromUtf8("2# 泵"))
                    && member.value("unresolved").toInt()==1,"A1 actual pump member owner and unparsed draft display");
    else eng::check(member.value("state")=="invalid" || member.value("state")=="single-owner",
                    "A1 legacy build-tree asset property qualification not invented");
    choose(context,{"pump-01"}); QTest::qWait(50);
    if(hasPump) eng::check(identityPart(inspector,"member").value("label").toString().contains(QString::fromUtf8("1# 泵")),
                          "A1 independently resolves real other pump owner");
    choose(context,{"metric-flow"}); QTest::qWait(50);
    eng::check(identityPart(inspector,"member").value("state")=="none"
               && identityPart(inspector,"explicit").value("state")=="unspecified",
              "A1 direct Tag graphic without member presentation not fabricated as object");
    eng::check(controller.editingRevision()==dualRev && controller.editingDocument()==dualBefore,
              "A1 real dual-pump readout and selection zero writes");
    const auto conveyorPath = QStringLiteral(HUAYAN_SOURCE_ROOT) + "/examples/projects/conveyor-monitoring-canonical.hy";
    eng::check(call(window,"openProjectAt",{conveyorPath}).toBool(),"A1 real non-pump project opens");
    QTest::qWait(120);
    const auto p = context->property("activePageId").toString();
    const auto c1 = itemOf(controller,p,"conveyor-1");
    const auto c2 = itemOf(controller,p,"conveyor-2");
    const auto before = controller.editingDocument();
    const int rev = controller.editingRevision();
    choose(context,{"conveyor-1"}); QTest::qWait(80);
    member=identityPart(inspector,"member"); asset=identityPart(inspector,"asset");
    eng::check(identityPart(inspector,"explicit").value("state")=="unspecified"
               && asset.value("label").toString().contains("component.industrial.belt-conveyor")
               && asset.value("label").toString().contains("0.1.0")
               && member.value("conflicts").toList().size()==3,
               "A1 actual conveyor pin and all three same-property declaration conflicts visible");
    if(hasConveyor) {
        eng::check(asset.value("state")=="matched" && member.value("state")=="single-owner"
                   && member.value("label").toString().contains("CONVEYOR-1")
                   && member.value("unresolved").toInt()==3,
                   "A1 real conveyor exact catalog and three valid unresolved owner references");
        const QString identityEvidence=qEnvironmentVariable("HUAYAN_A1_EVIDENCE_DIR");
        if (!identityEvidence.isEmpty()) eng::check(window->grabWindow().save(identityEvidence+"/a1-conveyor-identity.png"),
                    "A1 actual conveyor identity and conflict screenshot");
        choose(context,{"conveyor-2"}); QTest::qWait(50);
        eng::check(identityPart(inspector,"member").value("label").toString().contains("CONVEYOR-2"),
                   "A1 real second conveyor resolves independent owner");
    } else {
        eng::check(asset.value("state")=="unresolved" && member.value("state")=="invalid",
                   "A1 no installed conveyor definition declines asset and member qualification");
    }
    eng::check(controller.editingDocument()==before && controller.editingRevision()==rev,
              "A1 conveyor readout zero writes");
    // Test-only transactions construct malformed and multi-owner real
    // authority states. Inspector selection performs no additional write.
    const auto checkPatch = [&](QVariantMap patch, const QString& expectedState, const QString& expectedAsset,
                                const QString& expectedExplicit, int owners, const char* message) {
        const int txn=controller.beginOpenTransaction();
        patch.insert("id","conveyor-1");
        const auto receipt=controller.commitEditingCanvasItems(p,{patch,QVariantMap{{"id","conveyor-2"}}},controller.editingRevision());
        if(receipt.isEmpty()){eng::check(false,"A1 test-only authority patch admitted");controller.rollbackOpenTransaction(txn);return;}
        const auto patched=controller.editingDocument(); const int patchedRev=controller.editingRevision();
        choose(context,{"conveyor-1"}); QTest::qWait(50);
        auto members=identityPart(inspector,"member");
        eng::check(members.value("state")==expectedState
                   && identityPart(inspector,"asset").value("state")==expectedAsset
                   && identityPart(inspector,"explicit").value("state")==expectedExplicit
                   && (owners<0 || members.value("owners").toList().size()==owners)
                   && controller.editingDocument()==patched && controller.editingRevision()==patchedRev,message);
        controller.rollbackOpenTransaction(txn);
        eng::check(controller.editingDocument()==before && controller.editingRevision()==rev,
                   "A1 test-only rollback restores exact canonical project");
    };
    const auto refs1=c1.value("memberPresentationRefs").toList();
    const auto refs2=c2.value("memberPresentationRefs").toList();
    auto bad=refs1;
    auto broken=bad[0].toMap();broken["connectionId"]="invalid-connection";bad[0]=broken;
    checkPatch({{"memberPresentationRefs",bad}}, "invalid", hasConveyor?"matched":"unresolved", "unspecified", -1,
               "A1 malformed member connection visibly invalid without modifying project");
    auto mismatch=refs1;
    auto wrongMember=mismatch[0].toMap(); wrongMember["memberId"]=refs1[1].toMap().value("memberId"); mismatch[0]=wrongMember;
    checkPatch({{"memberPresentationRefs",mismatch}}, "invalid", hasConveyor?"matched":"unresolved", "unspecified",-1,
               "A1 connection target/member mismatch not accepted");
    auto nonBindable=refs1;
    auto wrongProperty=nonBindable[0].toMap();wrongProperty["targetProperty"]="not-bindable";nonBindable[0]=wrongProperty;
    checkPatch({{"memberPresentationRefs",nonBindable}}, "invalid",hasConveyor?"matched":"unresolved","unspecified",-1,
               "A1 non-bindable property visibly invalid");
    checkPatch({{"memberPresentationRefs",QVariantMap{{"length",0}}}}, "invalid",hasConveyor?"matched":"unresolved","unspecified",0,
               "A1 malformed array-like map is not no-references");
    checkPatch({{"sourceVersion","99.0.0"}}, "invalid", "unresolved","unspecified",0,
               "A1 wrong asset version cannot validate member property by newer definition");
    checkPatch({{"assetId","nonexistent.asset"}}, "invalid", "unresolved","unspecified",0,
               "A1 unknown asset identity cannot be shown as resolved");
    checkPatch({{"objectRef","not-a-real-object"}},hasConveyor?"single-owner":"invalid",hasConveyor?"matched":"unresolved","invalid",-1,
               "A1 invalid explicit object not inferred from member owner");
    if(hasConveyor) {
        auto mixed=QVariantList{refs1[0]};
        auto secondRef=refs2[1].toMap();
        secondRef["id"]=QUuid::createUuid().toString(QUuid::WithoutBraces);
        mixed.append(secondRef);
        checkPatch({{"memberPresentationRefs",mixed}}, "multiple-owners","matched","unspecified",2,
                   "A1 multiple validated member owners are displayed independently, no explicit object invented");
        checkPatch({{"objectRef",refs1[0].toMap().value("objectInstanceId")}}, "single-owner","matched","matched",1,
                   "A1 explicitly declared real object resolves without altering member identity");
    }
    eng::check(call(window,"openProjectAt",{QStringLiteral(A1_DUAL_PUMP_SAMPLE)}).toBool(),"A1 return true dual-pump after read-only identity examination");
    QTest::qWait(120);
}
int testA1(QQuickWindow* window, QObject* context, QQuickItem* canvas, ProjectDocumentController& controller,
           HyDesignerAppearance& appearance)
{
    window->resize(1920, 1080);
    appearance.setDesired("Light");
    auto* emptyCanvas = findItem(window->contentItem(), "a1EmptyCanvas");
    auto* emptyLabel = findItem(window->contentItem(), "a1EmptyCanvasLabel");
    eng::check(emptyCanvas && emptyCanvas->isVisible() && !canvas->isVisible()
               && emptyLabel && emptyLabel->property("text").toString() == QString::fromUtf8("打开工程开始设计"),
               "A1 no-authority state has a single honest canvas message");
    QTemporaryDir blankDir;
    ProjectDocumentController fixtureController;
    const auto blankId = fixtureController.createProject("A1 empty canonical", "", "designer").value("projectId").toString();
    const QString blankPath = blankDir.filePath("empty.hy");
    const QVariantMap blankSeed{{"project", QVariantMap{
        {"projectId", blankId}, {"name", "A1 empty canonical"}, {"status", "Draft"},
        {"pages", QVariantList{}}, {"entryPageId", QString{}}}}};
    eng::check(!blankId.isEmpty() && fixtureController.saveProject(blankPath, blankSeed),
               "A1 real authority writes an empty canonical fixture");
    eng::check(call(window, "openProjectAt", {blankPath}).toBool() && controller.hasEditingSession()
               && pages(controller).isEmpty() && controller.editingDocument().value("project").toMap().value("projectId")==blankId,
               "A1 real zero-page canonical file becomes valid editing session");
    QTest::qWait(100);
    eng::check(emptyCanvas->isVisible() && !canvas->isVisible()
               && emptyLabel->property("text").toString() == QString::fromUtf8("当前工程暂无画面")
               && !findItem(window->contentItem(),"a1Fit")->isEnabled(),
               "A1 zero-page renders only correct empty canvas and disables geometry");
    eng::check(call(window, "openProjectAt", {QStringLiteral(A1_DUAL_PUMP_SAMPLE)}).toBool(),
               "A1 opens actual dual-pump project");
    QTest::qWait(250);
    auto* identityInspector = findItem(window->contentItem(),"a1Inspector");
    if (!identityInspector) {eng::check(false,"A1 identity inspector exists");return 1;}
    testIdentity(window,context,identityInspector,controller);
    const auto pageId = context->property("activePageId").toString();
    const auto original = itemOf(controller, pageId, "pump-02");
    const auto other = itemOf(controller, pageId, "pump-01");
    auto* inspector = findItem(window->contentItem(), "a1Inspector");
    auto* search = findItem(window->contentItem(), "a1TreeSearch");
    auto* layer = qobject_cast<QQuickItem*>(canvas->property("canvasItemsLayerItem").value<QObject*>());
    if (original.isEmpty() || other.isEmpty() || !inspector || !search || !layer) {
        eng::check(false, "A1 real items / visual tree / inspector exist"); return 1;
    }
    int revision = controller.editingRevision();
    const auto initial = controller.editingDocument();
    const auto initialRows = normalize(context->property("resourceRows")).toList();
    QString firstPressureTitle, secondPressureTitle;
    for (const auto& entry : initialRows) {
        const auto row = entry.toMap();
        if (row.value("itemId")=="metric-pressure") firstPressureTitle=row.value("title").toString();
        if (row.value("itemId")=="labeled-pressure") secondPressureTitle=row.value("title").toString();
    }
    eng::check(!firstPressureTitle.isEmpty() && !secondPressureTitle.isEmpty()
               && firstPressureTitle != secondPressureTitle, "A1 duplicate authored labels have disambiguating type labels");
    eng::check(click(window,"a1Expand-"+pageId) && !findItem(window->contentItem(),"a1Resource-"+pageId+"-pump-02"),
               "A1 actual disclosure collapses children");
    eng::check(click(window,"a1Expand-"+pageId) && findItem(window->contentItem(),"a1Resource-"+pageId+"-pump-02"),
               "A1 actual disclosure expands real page children");
    eng::check(click(window,"a1Expand-"+pageId), "A1 collapse before filter");
    eng::check(click(window, "a1TreeSearch"), "A1 tree filter physically clickable");
    for (char key : QByteArray("pump-02")) QTest::keyClick(window, key);
    QTest::qWait(160);
    eng::check(findItem(window->contentItem(),"a1Resource-"+pageId+"-") &&
               findItem(window->contentItem(),"a1Resource-"+pageId+"-pump-02") &&
               !findItem(window->contentItem(),"a1Resource-"+pageId+"-pump-01"),
               "A1 filter includes matching child with parent despite collapsed state");
    eng::check(click(window, "a1Resource-" + pageId + "-pump-02"), "A1 filtered real tree item clicked");
    eng::check(selection(context).value("primaryWidgetId") == "pump-02"
               && normalize(inspector->property("item")).toMap() == original
               && inspector->property("objectLabel").toString() == QString::fromUtf8("未显式指定对象投影"),
               "A1 exact graphic selected and truthful unlinked readonly inspector");
    const QString evidence = qEnvironmentVariable("HUAYAN_A1_EVIDENCE_DIR");
    if (!evidence.isEmpty()) eng::check(window->grabWindow().save(evidence + "/a1-filtered-1920.png"), "A1 actual filtered light image");
    const auto point = [&](const QVariantMap& item, double dx=0.0, double dy=0.0) {
        return layer->mapToItem(window->contentItem(), {item.value("x").toDouble()+item.value("width").toDouble()/2+dx,
            item.value("y").toDouble()+item.value("height").toDouble()/2+dy}).toPoint();
    };
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, point(other));
    QTest::qWait(120);
    eng::check(selection(context).value("primaryWidgetId") == "pump-01"
               && normalize(inspector->property("item")).toMap() == other, "A1 canvas selection updates same inspector");
    eng::check(click(window, "a1TreeSearch"), "A1 filter reset");
    QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(window, Qt::Key_Backspace);
    QTest::qWait(120);
    eng::check(!findItem(window->contentItem(),"a1Resource-"+pageId+"-pump-01") &&
               selection(context).value("primaryWidgetId") == "pump-01",
               "A1 clearing filter restores collapse and preserves canvas selection");
    eng::check(click(window,"a1Expand-"+pageId), "A1 expands page again");
    auto* firstRow = findItem(window->contentItem(), "a1Resource-" + pageId + "-pump-01");
    eng::check(firstRow && firstRow->property("selected").toBool(), "A1 canvas mirrors selection into tree");
    QTest::mouseMove(window, QPoint(window->width()/2, 25)); QTest::qWait(120);
    if (!evidence.isEmpty()) eng::check(window->grabWindow().save(evidence + "/a1-light-1920.png"), "A1 actual light 1920 image");
    window->resize(1280,720); QTest::qWait(180);
    if (!evidence.isEmpty()) eng::check(window->grabWindow().save(evidence + "/a1-light-1280.png"), "A1 actual light 1280 image");
    const auto rows = normalize(context->property("resourceRows")).toList();
    QVariant oldRow;
    for (const auto& row : rows) if (row.toMap().value("itemId") == "pump-02") oldRow = row;
    eng::check(!oldRow.isNull(), "A1 real tree receipt");
    appearance.setDesired("Dark"); QTest::qWait(180);
    eng::check(appearance.effective() == "Dark" && controller.editingRevision() == revision
               && controller.editingDocument() == initial, "A1 theme changes application only");
    window->resize(1920,1080); QTest::qWait(180);
    if (!evidence.isEmpty()) eng::check(window->grabWindow().save(evidence + "/a1-dark-1920.png"), "A1 actual dark 1920 image");
    window->resize(1280, 720); QTest::qWait(180);
    eng::check(canvas->width() > 300 && inspector->isVisible(), "A1 compact canvas and inspector usable");
    if (!evidence.isEmpty()) eng::check(window->grabWindow().save(evidence + "/a1-dark-1280.png"), "A1 actual dark compact image");
    eng::check(click(window, "a1TreeToggle") && !findItem(window->contentItem(), "a1EngineeringTree")->isVisible(),
               "A1 tree panel can hide");
    eng::check(click(window, "a1InspectorToggle") && !inspector->isVisible(), "A1 inspector panel can hide");
    eng::check(click(window, "a1TreeToggle") && click(window, "a1InspectorToggle"), "A1 panels restore");
    eng::check(click(window, "a1100") && click(window, "a1Fit") && controller.editingRevision() == revision,
               "A1 viewport controls do not write");
    const auto second = controller.duplicateEditingPage(pageId, revision).value("id").toString();
    QTest::qWait(150);
    eng::check(!second.isEmpty() && !call(context, "activateResource", {oldRow}).toBool(),
               "A1 external edit rejects stale page-qualified resource receipt");
    eng::check(click(window, "a1Resource-" + second + "-") && context->property("activePageId") == second,
               "A1 real duplicated page selected using tree");
    eng::check(click(window, "a1Resource-" + pageId + "-") && context->property("activePageId") == pageId,
               "A1 returns via actual page tree");
    eng::check(click(window,"a1TreeSearch"),"A1 enter filter before switching projects");
    for (char key : QByteArray("pump-02")) QTest::keyClick(window,key);
    QTest::qWait(100);
    const auto beforeFailure = controller.editingDocument();
    eng::check(!call(window, "openProjectAt", {blankDir.filePath("missing.hy")}).toBool()
               && controller.editingDocument()==beforeFailure && search->property("text")=="pump-02",
               "A1 failed open retains previous authority and filter");
    eng::check(call(window, "openProjectAt", {QStringLiteral(A0_TANK_SAMPLE)}).toBool(), "A1 opens non-pump project");
    eng::check(search->property("text").toString().isEmpty(), "A1 successful real project switch clears old search");
    QTest::qWait(140);
    eng::check(!call(context, "activateResource", {oldRow}).toBool()
               && normalize(inspector->property("item")).toMap().isEmpty(), "A1 old tree receipt, inspector cleared on project switch");
    eng::check(call(window, "openProjectAt", {QStringLiteral(A1_DUAL_PUMP_SAMPLE)}).toBool(), "A1 reopen dual-pump");
    QTest::qWait(140);
    window->resize(1920,1080);
    QTest::qWait(180);
    revision = controller.editingRevision();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, point(original));
    QTest::mouseMove(window, point(original,68,40),80);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, point(original,68,40));
    QTest::qWait(160);
    auto moved = itemOf(controller,pageId,"pump-02");
    auto preserved = moved; preserved.insert("x",original.value("x")); preserved.insert("y",original.value("y"));
    eng::check(controller.editingRevision() == revision+1 && preserved == original && moved != original
               && itemOf(controller,pageId,"pump-01") == other && normalize(inspector->property("item")).toMap()==moved,
               "A1 real drag once; inspector and canonical revision agree; other fields preserved");
    eng::check(!findItem(window->contentItem(),"a1OpenProject")->isEnabled()
               && !call(window,"openProjectAt",{QStringLiteral(A0_TANK_SAMPLE)}).toBool()
               && controller.editingRevision()==revision+1,
               "A1 dirty state blocks open without discarding authority");
    QTest::mouseClick(window,Qt::LeftButton,Qt::ShiftModifier,point(other));
    QTest::qWait(120);
    eng::check(selection(context).value("identityKind")=="multiple"
               && normalize(inspector->property("item")).toMap().isEmpty(), "A1 multiselection clears single inspector");
    const QPoint blank = layer->mapToItem(window->contentItem(), {10,10}).toPoint();
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, blank);
    QTest::qWait(120);
    eng::check(selection(context).value("identityKind")=="none"
               && normalize(inspector->property("item")).toMap().isEmpty()
               && controller.editingRevision()==revision+1, "A1 actual blank click clears single/multi inspector without write");
    // Actual Qt plugin capability; source SVG is already embedded in the shared QRC.
    eng::check(QImageReader::supportedImageFormats().contains("svg"), "A1 actual Qt SVG decoder available");
    return eng::g_failures ? 1 : 0;
}
}

int main(int argc, char** argv)
{
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    QTemporaryDir settingsDir;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    QCoreApplication::setOrganizationName(QStringLiteral("HuayanA1Qualification"));
    QCoreApplication::setApplicationName(QStringLiteral("Designer"));
    HyDesignerAppearance appearance(app);
    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("designerAppearance"), &appearance);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/shell/HyCanvasCenteredShell.qml")));
    if (engine.rootObjects().isEmpty()) { eng::check(false, "actual A0 entry loads"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    auto* context = window ? window->findChild<QObject*>("canvasInteractionContext") : nullptr;
    auto* canvas = window ? window->findChild<QQuickItem*>("a0CanvasPanel") : nullptr;
    auto* input = window ? window->findChild<QQuickItem*>("a0CanvasInput") : nullptr;
    if (!window || !context || !canvas || !input) {
        eng::check(false, "actual A0 canvas and context exist"); return 1;
    }
    window->show();
    QTest::qWait(200);
    if (app.arguments().contains("--a1")) {
        const int a1 = testA1(window, context, canvas, controller, appearance);
        auto* theme = engine.singletonInstance<QObject*>("Huayan.DesignSystem", "HyTheme");
        if (!theme) { eng::check(false, "A1 canonical theme singleton exists"); return 1; }
        appearance.setDesired("Dark");
        QTest::qWait(60);
        QObject otherProvider;
        const QVariant owner = QVariant::fromValue(static_cast<QObject*>(&appearance));
        const QVariant other = QVariant::fromValue(&otherProvider);
        eng::check(theme->property("effective").toString() == "Dark", "A1 actual shell owns active dark provider");
        call(theme, "detachAppearance", {other});
        call(theme, "detachAppearance", {QVariant::fromValue(static_cast<QObject*>(nullptr))});
        eng::check(theme->property("effective").toString() == "Dark", "A1 wrong/null provider cannot clear active provider");
        call(theme, "detachAppearance", {owner});
        eng::check(theme->property("desired").toString() == "System"
                   && theme->property("effective").toString() == "Light", "A1 matching detach restores default theme");
        call(theme, "detachAppearance", {owner});
        eng::check(theme->property("effective").toString() == "Light", "A1 repeated detach is idempotent");
        call(theme, "attachAppearance", {owner});
        eng::check(theme->property("effective").toString() == "Dark", "A1 reattach restores real provider theme");
        delete window;
        QCoreApplication::processEvents();
        eng::check(theme->property("desired").toString() == "System"
                   && theme->property("effective").toString() == "Light", "A1 actual window destruction releases its provider");
        return a1 || eng::g_failures ? 1 : 0;
    }
    const int emptyRev = controller.editingRevision();
    eng::check(token(context).toMap().isEmpty() && controller.editingRevision() == emptyRev,
               "no authority cannot start geometry");
    const auto pump = QStringLiteral(A0_PUMP_SAMPLE);
    const auto tank = QStringLiteral(A0_TANK_SAMPLE);
    eng::check(call(window, "openProjectAt", {pump}).toBool(), "open real engineering sample");
    QTest::qWait(180);
    const auto pageId = context->property("activePageId").toString();
    const auto firstPage = pages(controller).first().toMap();
    const auto items = firstPage.value("items").toList();
    if (items.size() < 2) { eng::check(false, "real sample contains two items"); return 1; }
    const auto id = items[0].toMap().value("id").toString();
    const auto otherId = items[1].toMap().value("id").toString();
    const auto original = itemOf(controller, pageId, id);
    const auto other = itemOf(controller, pageId, otherId);
    choose(context, {id, otherId});
    eng::check(selection(context).value("identityKind").toString() == "multiple"
               && token(context).toMap().isEmpty(), "multiple cannot start single-item command");
    choose(context, {});
    eng::check(selection(context).value("primaryWidgetId").toString().isEmpty()
               && token(context).toMap().isEmpty(), "empty clears single identity");
    choose(context, {id});
    const auto old = token(context);
    const int oldRevision = controller.editingRevision();
    const auto duplicate = controller.duplicateEditingPage(pageId, oldRevision);
    const auto second = duplicate.value("id").toString();
    if (second.isEmpty()) { eng::check(false, "actual authority makes second page"); return 1; }
    const int twoPagesRev = controller.editingRevision();
    auto refreshed = old.toMap();
    refreshed.insert("expectedRevision", twoPagesRev);
    eng::check(!commit(context, refreshed, 20, 20) && controller.editingRevision() == twoPagesRev,
               "caller cannot refresh frozen revision after an external edit");
    eng::check(!commit(context, old, original.value("x").toDouble() + 10, original.value("y").toDouble())
               && controller.editingRevision() == twoPagesRev
               && itemOf(controller, pageId, id) == original,
               "external edit invalidates gesture without writing");
    choose(context, {id});
    const auto firstToken = token(context);
    eng::check(call(context, "switchPage", {second}).toBool(), "switch stable real second page");
    eng::check(!commit(context, firstToken, 20, 20) && controller.editingRevision() == twoPagesRev,
               "cross-page late gesture rejected");
    eng::check(call(context, "switchPage", {pageId}).toBool(), "return first real page");
    choose(context, {id});
    const auto samePageToken = token(context);
    choose(context, {otherId});
    choose(context, {id});
    eng::check(!commit(context, samePageToken, 20, 20) && controller.editingRevision() == twoPagesRev,
               "away-and-back selection cannot revive token");
    choose(context, {id});
    const auto sameFileToken = token(context);
    eng::check(call(window, "openProjectAt", {pump}).toBool(), "explicitly reopen same source");
    const int reopenedRev = controller.editingRevision();
    eng::check(!commit(context, sameFileToken, 20, 20) && controller.editingRevision() == reopenedRev,
               "same project ID and source still invalidate a previous session token");
    choose(context, {id});
    const auto crossProject = token(context);
    eng::check(call(window, "openProjectAt", {tank}).toBool(), "open different real project");
    const int tankRev = controller.editingRevision();
    const auto tankDocument = controller.editingDocument();
    eng::check(!commit(context, crossProject, 20, 20)
               && controller.editingRevision() == tankRev
               && controller.editingDocument() == tankDocument, "wrong project cannot receive old gesture");
    eng::check(call(window, "openProjectAt", {pump}).toBool(), "return original real file");
    QTest::qWait(180);
    const auto before = controller.editingDocument();
    const int beforeRev = controller.editingRevision();
    choose(context, {id});
    const auto abaToken = token(context);
    const int txn = controller.beginOpenTransaction();
    eng::check(controller.updateEditingItem(id, QVariantMap{{"x", original.value("x").toDouble() + 24}})
               && controller.editingRevision() == beforeRev + 1,
               "real same-page mutation advances revision within open transaction");
    controller.rollbackOpenTransaction(txn);
    eng::check(controller.editingRevision() == beforeRev && controller.editingDocument() == before,
               "real rollback restores same document and revision");
    eng::check(!commit(context, abaToken, 20, 20) && controller.editingRevision() == beforeRev
               && controller.editingDocument() == before,
               "revision ABA cannot revive the previous gesture");
    // The real rollback above emits editingDocumentChanged when document
    // content differs: an automatically reprojected current gesture is legal.
    const auto restoredProjection = normalize(canvas->property("canvasWidgets")).toList();
    eng::check(!restoredProjection.isEmpty()
               && restoredProjection.first().toMap().value("x") == original.value("x"),
               "content-changing rollback reprojects the restored canonical position");
    choose(context, {id});
    const auto revisionOnlyToken = token(context);
    const int revisionOnlyTxn = controller.beginOpenTransaction();
    QSignalSpy documentSignals(&controller, &ProjectDocumentController::editingDocumentChanged);
    QSignalSpy revisionSignals(&controller, &ProjectDocumentController::editingRevisionChanged);
    const QVariantMap equivalentPatch{{"project", QVariantMap{{"pages", QVariantList{
        QVariantMap{{"id", pageId}, {"items", QVariantList{}}}}}}}};
    eng::check(controller.applyUiProjectionPatch(equivalentPatch, beforeRev)
               && controller.editingRevision() == beforeRev + 1
               && controller.editingDocument() == before && documentSignals.count() == 0,
               "real equivalent save projection advances only revision");
    controller.rollbackOpenTransaction(revisionOnlyTxn);
    eng::check(controller.editingRevision() == beforeRev && controller.editingDocument() == before
               && documentSignals.count() == 0 && revisionSignals.count() == 2
               && !commit(context, revisionOnlyToken, 20, 20),
               "revision-only rollback cannot revive gesture");
    eng::check(token(context).toMap().isEmpty(), "revision-only rollback stale projection cannot start a gesture");
    eng::check(call(context, "switchPage", {pageId}).toBool(),
               "explicit same-page reprojection restores fresh context");
    choose(context, {id});
    const auto noMove = token(context);
    eng::check(commit(context, noMove, original.value("x").toDouble(), original.value("y").toDouble())
               && controller.editingDocument() == before && controller.editingRevision() == beforeRev,
               "same coordinates do not create revision");
    const auto bad = token(context);
    eng::check(!commit(context, bad, -10.0, 20.0) && controller.editingRevision() == beforeRev,
               "illegal position refuses write");

    // Actual user gesture through the feature shell's input layer over the real
    // CanvasPanel item; the preceding probes target intentional stale contracts.
    auto* layer = qobject_cast<QQuickItem*>(canvas->property("canvasItemsLayerItem").value<QObject*>());
    if (!layer) { eng::check(false, "canvas projection layer"); return 1; }
    const QPointF start = layer->mapToItem(window->contentItem(),
        QPointF(original.value("x").toDouble() + original.value("width").toDouble() / 2,
                original.value("y").toDouble() + original.value("height").toDouble() / 2));
    const QPointF finish = layer->mapToItem(window->contentItem(),
        QPointF(original.value("x").toDouble() + original.value("width").toDouble() / 2 + 80,
                original.value("y").toDouble() + original.value("height").toDouble() / 2 + 48));
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, start.toPoint());
    QTest::mouseMove(window, finish.toPoint(), 80);
    eng::check(controller.editingRevision() == beforeRev && controller.editingDocument() == before,
               "pointer preview changes no canonical document");
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, finish.toPoint());
    QTest::qWait(130);
    const auto moved = itemOf(controller, pageId, id);
    auto restored = moved;
    restored.insert("x", original.value("x"));
    restored.insert("y", original.value("y"));
    eng::check(controller.editingRevision() == beforeRev + 1
               && moved.value("x") != original.value("x")
               && moved.value("y") != original.value("y"),
               "actual pointer release commits exactly one true position edit");
    eng::check(restored == original && itemOf(controller, pageId, otherId) == other,
               "all non-position fields and other item preserved");
    eng::check(window->property("projectDirty").toBool(), "actual receipt marks unsaved state");
    eng::check(selection(context).value("primaryWidgetId").toString() == id,
               "selection stays on same stable identity after real commit");
    return eng::g_failures ? 1 : 0;
}
