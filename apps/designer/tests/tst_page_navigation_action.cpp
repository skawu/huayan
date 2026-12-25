// ZenTao task 10 / story 47 AC02: production Controller -> canonical save -> reopen.
#include "projectdocumentcontroller.h"
#include "hypageactionedit.h"
#include "core/widgets/widgetfactory.h"
#include "uibridge/actionexecutor.h"

#include <QGuiApplication>
#include <QQuickWindow>
#include <QQuickItem>
#include <QSGRendererInterface>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QTest>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <cstdio>

namespace {
int failures = 0;
void check(bool pass, const char *message)
{
    std::printf("[%s] %s\n", pass ? "PASS" : "FAIL", message);
    if (!pass) ++failures;
}

QVariantMap widget(QString id)
{
    return {{"id", id}, {"type", QStringLiteral("IndustrialActionEntry")},
            {"x", 20}, {"y", 20}, {"width", 120}, {"height", 70}};
}

QVariantMap page(QString id, QVariantList items)
{
    return {{"id", id}, {"title", QStringLiteral("同名页面")}, {"width", 1920},
            {"height", 1080}, {"items", items}};
}

QVariantMap context(const ProjectDocumentController &controller,
                    const QString &projectId, const QString &objectId)
{
    return controller.editingPageActionContext(projectId, objectId);
}

QVariantMap currentWidget(const ProjectDocumentController &controller, int p, int i)
{
    return controller.editingDocument().value("project").toMap().value("pages")
        .toList()[p].toMap().value("items").toList()[i].toMap();
}

int choiceIndex(const QVariantList &choices, const QString &id)
{
    for (int i=0; i<choices.size(); ++i)
        if (choices[i].toMap().value("id").toString() == id) return i;
    return -1;
}
bool clickChoice(QQuickWindow *window, QObject *control, int index)
{
    auto *item = qobject_cast<QQuickItem*>(control);
    if (!window || !item || !item->isVisible() || !item->property("enabled").toBool() || index < 0) return false;
    const QPointF p = item->mapToItem(window->contentItem(), QPointF(item->width()/2, item->height()/2));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, p.toPoint());
    QTest::qWait(80);
    QTest::keyClick(window, Qt::Key_Home);
    for (int i=0; i<index; ++i) QTest::keyClick(window, Qt::Key_Down);
    QTest::keyClick(window, Qt::Key_Return);
    QTest::qWait(80);
    return item->property("currentIndex").toInt() == index;
}
QString targetOf(const QVariantMap &ctx)
{
    for (const auto &entry : ctx.value("entries").toList()) {
        const auto row = entry.toMap();
        if (row.value("trigger").toString() == "actionTriggered")
            return row.value("pageId").toString();
    }
    return {};
}
} // namespace

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc, argv);
    QTemporaryDir temp;
    const auto path = temp.filePath("navigation.hy");
    const QVariantMap unrelated{{"id", "prior"}, {"type", "writeTag"},
        {"trigger", "other"}, {"enabled", false}, {"parameters", QVariantMap{{"tag", "preserved"}}}};
    auto left = widget("left");
    left["actionModels"] = QVariantList{unrelated};
    left["retained"] = QStringLiteral("opaque");
    auto right = widget("right");
    right["actions"] = QVariantMap{{"other", QVariantMap{{"type", "setProperty"}, {"property", "visible"}}}};
    ProjectDocumentController controller;
    const auto created = controller.createProject("真实页面跳转", "AC02", "designer");
    const QString projectId = created.value("projectId").toString();
    check(!projectId.isEmpty(), "project identity available");
    QVariantMap seed{{"project", QVariantMap{
        {"projectId", projectId}, {"name", QStringLiteral("真实页面跳转")}, {"status", "Draft"},
        {"entryPageId", "page-a"}, {"pages", QVariantList{
            page("page-a", {left, right}), page("page-b", {}), page("page-c", {})}}}}};
    check(controller.beginEditing(seed), "real Controller editing session");
    const auto initial = context(controller, projectId, "left");
    check(initial.value("triggers").toStringList().contains("actionTriggered"), "existing component metadata supplies real navigation signal");
    check(initial.value("pages").toList().size() == 3
        && initial.value("pages").toList()[0].toMap().value("label")
           != initial.value("pages").toList()[1].toMap().value("label"),
          "duplicate labels expose stable distinct IDs");
    const int rev = controller.editingRevision();
    const auto stale = controller.editingDocument();
    check(!controller.editPageNavigationAction("wrong-project", "left", "actionTriggered", "page-b", false, rev),
        "foreign project identity rejected");
    check(!controller.editPageNavigationAction(projectId, "missing", "actionTriggered", "page-b", false, rev),
        "missing source object rejected");
    check(!controller.editPageNavigationAction(projectId, "left", "actionTriggered", "missing", false, rev),
        "missing target rejected");
    check(!controller.editPageNavigationAction(projectId, "left", "invented", "page-b", false, rev),
        "undeclared trigger rejected");
    check(controller.editingDocument() == stale && controller.editingRevision() == rev,
        "negative operations make no partial writes");
    check(controller.editPageNavigationAction(projectId, "left", "actionTriggered", "page-b", false, rev),
        "structured navigation written through real Controller");
    check(!controller.editPageNavigationAction(projectId, "left", "actionTriggered", "page-c", false, rev),
        "stale revision rejected");
    check(targetOf(context(controller, projectId, "left")) == "page-b", "source-specific action readback");
    check(targetOf(context(controller, projectId, "right")).isEmpty(), "other object unchanged");
    check(currentWidget(controller, 0, 0).value("actionModels").toList().first() == unrelated,
        "unrelated control model remains byte-equivalent variant");
    check(controller.editPageNavigationAction(projectId, "right", "actionTriggered", "page-c", false,
        controller.editingRevision()), "legacy-only editor does not introduce shadowing models");
    check(currentWidget(controller, 0, 1).value("actionModels").toList().isEmpty()
        && currentWidget(controller, 0, 1).value("actions").toMap().contains("other"),
        "legacy other trigger remains effective and unchanged");
    check(controller.renameEditingPage("page-b", "新页面名称", controller.editingRevision()), "target rename");
    check(targetOf(context(controller, projectId, "left")) == "page-b", "stable target survives rename");
    check(controller.saveEditingProject(path), "canonical saved through production path");
    ProjectDocumentController reopened;
    check(reopened.beginEditing(reopened.loadProject(path)), "independent Controller reopens actual file");
    check(targetOf(context(reopened, projectId, "left")) == "page-b", "structured jump survives reopen");
    check(targetOf(context(reopened, projectId, "right")) == "page-c", "independent legacy jump survives reopen");
    check(reopened.removeEditingPage("page-b", reopened.editingRevision()), "target page removed");
    const auto rows = context(reopened, projectId, "left").value("entries").toList();
    bool foundInvalid = false;
    for (const auto &row : rows)
        if (row.toMap().value("trigger").toString() == "actionTriggered")
            foundInvalid = !row.toMap().value("valid").toBool();
    check(foundInvalid, "existing vanished target is disclosed, not selected as valid");
    check(reopened.editPageNavigationAction(projectId, "left", "actionTriggered", "page-c", false,
            reopened.editingRevision()), "dangling navigation can be repaired");
    check(reopened.editPageNavigationAction(projectId, "left", "actionTriggered", "", true,
            reopened.editingRevision()), "explicit removal of navigation only");
    check(targetOf(context(reopened, projectId, "left")).isEmpty()
            && currentWidget(reopened, 0, 0).value("actionModels").toList().size() == 1,
            "deletion preserves unrelated action");
    check(reopened.saveEditingProject(path), "repair/removal persist");
    ProjectDocumentController last;
    check(last.beginEditing(last.loadProject(path)), "removal candidate reopens");
    check(targetOf(context(last, projectId, "left")).isEmpty()
            && targetOf(context(last, projectId, "right")) == "page-c", "removed action does not resurrect or affect other object");

    // Legacy global ambiguity still fails closed, while an explicit valid
    // owner page enables isolated editing of a legitimate historic identity.
    {
        ProjectDocumentController scoped;
        const auto scopedCreated = scoped.createProject("隔离页面动作", "AC02", "designer");
        const auto scopedId = scopedCreated.value("projectId").toString();
        const auto scopedPath = temp.filePath("navigation-scoped.hy");
        auto badString = widget("bad-string");
        badString["actionModels"] = QVariantList{QVariantMap{{"id", "bad1"}, {"type", "switchPage"},
            {"trigger", "actionTriggered"}, {"enabled", QStringLiteral("true")}, {"parameters", QVariantMap{{"pageId", "page-a"}}}}};
        auto badNumber = widget("bad-number");
        badNumber["actionModels"] = QVariantList{QVariantMap{{"id", "bad2"}, {"type", "switchPage"},
            {"trigger", "actionTriggered"}, {"enabled", 1}, {"parameters", QVariantMap{{"pageId", "page-a"}}}}};
        QVariantMap duplicateSeed{{"project", QVariantMap{{"projectId", scopedId},
            {"name", QStringLiteral("隔离页面动作")}, {"status", "Draft"}, {"entryPageId", "page-a"},
            {"pages", QVariantList{page("page-a", {widget("same")}), page("page-b", {widget("same")}), page("page-c", {})}}}}};
        check(scoped.beginEditing(duplicateSeed), "actual controller opens legitimate same-ID pages for scoped edit");
        check(scoped.editingPageActionContext(scopedId, "same").isEmpty()
                && scoped.editingPageActionContextInPage(scopedId, "page-a", "same").value("ownerPageId") == "page-a"
                && scoped.editingPageActionContextInPage(scopedId, "page-b", "same").value("ownerPageId") == "page-b",
            "unscoped ambiguity still rejects while explicit owner pages are independent");
        const int scopedRev = scoped.editingRevision();
        const auto beforeScoped = scoped.editingDocument();
        // Negative malformed data is intentionally not part of the valid save fixture.
        ProjectDocumentController negative;
        QVariantMap negativeSeed = duplicateSeed;
        QVariantMap negativeProject = negativeSeed.value("project").toMap();
        auto negativePages = negativeProject.value("pages").toList();
        negativePages[2] = page("page-c", {badString, badNumber});
        negativeProject["pages"] = negativePages;
        negativeSeed["project"] = negativeProject;
        check(negative.beginEditing(negativeSeed), "isolated in-memory malformed action fixture");
        const auto negativeBefore = negative.editingDocument();
        const int negativeRev = negative.editingRevision();
        for (const QString& bad : {QStringLiteral("bad-string"), QStringLiteral("bad-number")}) {
            const auto entry = negative.editingPageActionContextInPage(scopedId, "page-c", bad).value("entries").toList();
            check(entry.size() == 1 && !entry[0].toMap().value("editable").toBool()
                    && !negative.editPageNavigationActionInPage(scopedId, "page-c", bad, "actionTriggered", "page-b", false, negativeRev)
                    && negative.editingDocument() == negativeBefore && negative.editingRevision() == negativeRev,
                "malformed enabled flag is read-only and rejected without engineering mutation");
        }
        check(!scoped.editPageNavigationActionInPage(scopedId, "missing", "same", "actionTriggered", "page-c", false, scopedRev)
                && !scoped.editPageNavigationActionInPage("wrong", "page-a", "same", "actionTriggered", "page-c", false, scopedRev)
                && scoped.editingDocument() == beforeScoped,
            "unknown source page and foreign project cannot mutate duplicate item");
        check(scoped.editPageNavigationActionInPage(scopedId, "page-a", "same", "actionTriggered", "page-c", false, scopedRev)
                && targetOf(scoped.editingPageActionContextInPage(scopedId, "page-a", "same")) == "page-c"
                && targetOf(scoped.editingPageActionContextInPage(scopedId, "page-b", "same")).isEmpty(),
            "page-qualified edit changes actual target only on first owner page");
        check(!scoped.editPageNavigationActionInPage(scopedId, "page-b", "same", "actionTriggered", "page-a", false, scopedRev)
                && scoped.editPageNavigationActionInPage(scopedId, "page-b", "same", "actionTriggered", "page-a", false, scoped.editingRevision()),
            "old scoped revision rejected and current second owner succeeds");
        check(scoped.saveEditingProject(scopedPath), "page-qualified actions save through actual engineering authority");
        ProjectDocumentController scopedReopened;
        check(scopedReopened.beginEditing(scopedReopened.loadProject(scopedPath)), "scoped actions reopen independently");
        check(targetOf(scopedReopened.editingPageActionContextInPage(scopedId, "page-a", "same")) == "page-c"
                && targetOf(scopedReopened.editingPageActionContextInPage(scopedId, "page-b", "same")) == "page-a",
            "page-specific action targets persist without cross-page aliasing");
    }
    // Drive the independent real Shell action route and its actual controls.
    {
        ProjectDocumentController guiController;
        QQmlApplicationEngine engine;
        engine.addImportPath("qrc:/");
        engine.rootContext()->setContextProperty("projectDocumentController", &guiController);
        engine.load(QUrl("qrc:/apps/designer/qml/app/HyDesignerApp.qml"));
        QObject *shell = engine.rootObjects().isEmpty() ? nullptr : engine.rootObjects().first();
        check(shell && shell->objectName() == "HyDesignerShell", "production Shell loaded");
        if (shell) {
            QMetaObject::invokeMethod(shell, "openProjectAt", Q_ARG(QVariant, QVariant(path)));
            QTest::qWait(100);
            QMetaObject::invokeMethod(shell, "activatePage", Q_ARG(QVariant, QVariant("actionEditor")));
            auto *window = qobject_cast<QQuickWindow*>(shell);
            if (window) { window->resize(1600, 1080); window->show(); }
            QTest::qWait(250);
            QObject *loader = shell->findChild<QObject *>("pageHost");
            QObject *panel = loader ? loader->property("item").value<QObject *>() : nullptr;
            QObject *sourcePage = panel ? panel->findChild<QObject *>("pageActionSourcePage") : nullptr;
            QObject *sourceObject = panel ? panel->findChild<QObject *>("pageActionSourceObject") : nullptr;
            check(panel && panel->objectName() == "pageNavigationActionWorkspace" && sourcePage && sourceObject,
                "independent formal action workspace with real source choices loaded");
            if (panel && sourcePage && sourceObject) {
                check(clickChoice(window, sourcePage, choiceIndex(panel->property("sourcePageChoices").toList(), "page-a")),
                    "actual GUI selects source page by stable identity");
                check(clickChoice(window, sourceObject, choiceIndex(panel->property("sourceObjectChoices").toList(), "left")),
                    "actual GUI selects source widget in that page");
            }
            QObject *trigger = panel ? panel->findChild<QObject *>("pageActionTrigger") : nullptr;
            QObject *target = panel ? panel->findChild<QObject *>("pageActionTarget") : nullptr;
            QObject *apply = panel ? panel->findChild<QObject *>("pageActionApply") : nullptr;
            check(trigger && target && apply, "actual page action controls loaded in production panel");
            if (trigger && target && apply) {
                check(!apply->property("enabled").toBool(), "empty editor cannot submit");
                check(clickChoice(window, trigger, 0), "actual trigger control accepts declared action");
                const auto choices = panel->property("actionPageChoices").toList();
                int targetIndex = -1;
                for (int i = 0; i < choices.size(); ++i)
                    if (choices[i].toMap().value("id").toString() == "page-c") targetIndex = i;
                check(targetIndex >= 0, "actual panel offers real target ID");
                if (targetIndex >= 0) {
                    check(clickChoice(window, target, targetIndex), "actual target control selects real destination");
                    check(apply->property("enabled").toBool(), "verified target enables submit");
                    auto *applyItem = qobject_cast<QQuickItem*>(apply);
                    check(window && applyItem && applyItem->isVisible(), "real apply control is mouse-accessible");
                    if (window && applyItem) {
                        const auto p = applyItem->mapToItem(window->contentItem(), QPointF(applyItem->width()/2, applyItem->height()/2));
                        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, p.toPoint());
                        QTest::qWait(150);
                    }
                    check(targetOf(context(guiController, projectId, "left")) == "page-c",
                        "real GUI panel button edits authoritative selected object");
                    check(shell->property("projectDirty").toBool(), "actual user action marks project unsaved");
                    QVariant saved;
                    QMetaObject::invokeMethod(shell, "commitProject", Q_RETURN_ARG(QVariant, saved),
                                             Q_ARG(QVariant, QVariant(path)));
                    check(saved.toBool(), "production Shell save action");
                }
            }
        }
    }
    ProjectDocumentController guiReopened;
    check(guiReopened.beginEditing(guiReopened.loadProject(path)), "GUI document opens independently");
    check(targetOf(context(guiReopened, projectId, "left")) == "page-c",
        "GUI-authored navigation survives Shell exit and new Controller");

    // Load the existing Runtime scene and the real action-entry component.
    // Production ActionExecutor (no field I/O) drives existing Runtime dispatch.
    {
        WidgetFactory catalog;
        ActionExecutor executor;
        QSignalSpy executed(&executor, &ActionExecutor::actionExecuted);
        QSignalSpy failed(&executor, &ActionExecutor::actionFailed);
        QQmlEngine engine;
        engine.addImportPath("qrc:/");
        engine.rootContext()->setContextProperty("widgetFactory", &catalog);
        engine.rootContext()->setContextProperty("actionExecutor", &executor);
        QQmlComponent component(&engine, QUrl("qrc:/apps/runtime/qml/app/HyRuntimeScene.qml"));
        QObject *scene = component.create();
        check(scene != nullptr, "existing Runtime scene loaded");
        if (scene) {
            check(scene->setProperty("projectDocument", guiReopened.editingDocument()),
                  "Runtime scene receives saved canonical presentation projection");
            QTest::qWait(50);
            QMetaObject::invokeMethod(scene, "updateCurrentPage");
            QTest::qWait(100);
            std::printf("Runtime page facts: %s / %s / %d\n",
                scene->property("hasProjectPages").toBool() ? "has pages" : "no pages",
                qPrintable(scene->property("currentPageId").toString()),
                scene->property("widgetCount").toInt());
            check(scene->property("currentPageId").toString() == "page-a", "Runtime displays source page");
            QObject *entry = scene->findChild<QObject *>("left");
            check(entry && entry->metaObject()->indexOfSignal("actionTriggered()") >= 0,
                  "actual Runtime entry has executable navigation trigger");
            if (entry) {
                executor.registerActions({QVariantMap{{"id", "test-missing"},
                    {"type", "switchPage"}, {"pageId", "not-a-page"}}}, entry);
                executor.executeAction("test-missing");
                check(failed.count() == 1 && executed.isEmpty()
                    && scene->property("currentPageId").toString() == "page-a",
                    "Runtime unknown target rejects without false executed signal");
                QObject foreign;
                executor.registerActions({QVariantMap{{"id", "test-foreign"}, {"type", "switchPage"},
                    {"pageId", "page-c"}}}, &foreign);
                executor.executeAction("test-foreign");
                check(failed.count() == 2 && executed.isEmpty()
                    && scene->property("currentPageId").toString() == "page-a",
                    "foreign Runtime source cannot target this scene");
                QMetaObject::invokeMethod(entry, "actionTriggered");
                QTest::qWait(100);
                check(scene->property("currentPageId").toString() == "page-c"
                    && executed.count() == 1 && failed.count() == 2,
                    "production Runtime dispatch really switches to saved stable target");
            }
            delete scene;
        }
    }
    // Two production Runtime scenes loading the exact same saved stable
    // model ID must register independently. No source-less lookup can ever
    // dispatch another scene's action; unloading purges only its own handles.
    {
        auto doc = guiReopened.editingDocument();
        auto project = doc.value("project").toMap();
        auto pages = project.value("pages").toList();
        auto firstPage = pages.first().toMap();
        auto items = firstPage.value("items").toList();
        QString stableId;
        for (const auto &model : items.first().toMap().value("actionModels").toList())
            if (model.toMap().value("trigger") == "actionTriggered")
                stableId = model.toMap().value("id").toString();
        check(!stableId.isEmpty(), "two scenes share a real persisted stable action ID");
        auto disabledLegacy = widget("disabled-legacy");
        disabledLegacy["actions"] = QVariantMap{{"actionTriggered", QVariantMap{
            {"id", "legacy-disabled"}, {"type", "switchPage"}, {"pageId", "page-c"}, {"enabled", false}}}};
        auto malformedEnabled = widget("malformed-enabled");
        malformedEnabled["actions"] = QVariantMap{{"actionTriggered", QVariantMap{
            {"id", "legacy-malformed-enabled"}, {"type", "switchPage"}, {"pageId", "page-c"}, {"enabled", "false"}}}};
        auto disabledStructured = widget("disabled-structured");
        disabledStructured["actionModels"] = QVariantList{QVariantMap{
            {"id", "structured-disabled"}, {"trigger", "actionTriggered"}, {"type", "switchPage"},
            {"parameters", QVariantMap{{"pageId", "page-c"}}}, {"enabled", false}}};
        items << disabledLegacy << malformedEnabled << disabledStructured;
        firstPage["items"] = items;
        pages[0] = firstPage;
        project["pages"] = pages;
        doc["project"] = project;

        WidgetFactory catalog;
        ActionExecutor executor;
        QSignalSpy executing(&executor, &ActionExecutor::actionExecuting);
        QSignalSpy executed(&executor, &ActionExecutor::actionExecuted);
        QSignalSpy failed(&executor, &ActionExecutor::actionFailed);
        QQmlEngine engine;
        engine.addImportPath("qrc:/");
        engine.rootContext()->setContextProperty("widgetFactory", &catalog);
        engine.rootContext()->setContextProperty("actionExecutor", &executor);
        QQmlComponent component(&engine, QUrl("qrc:/apps/runtime/qml/app/HyRuntimeScene.qml"));
        QObject *a = component.create();
        QObject *b = component.create();
        check(a && b, "two actual Runtime scenes with shared production executor");
        if (a && b) {
            a->setProperty("projectDocument", doc);
            b->setProperty("projectDocument", doc);
            QTest::qWait(50);
            QMetaObject::invokeMethod(a, "updateCurrentPage");
            QMetaObject::invokeMethod(b, "updateCurrentPage");
            QTest::qWait(100);
            auto current = [](QObject *scene) { return scene->property("currentPageId").toString(); };
            auto select = [](QObject *scene, const QString &id) {
                QVariant selected;
                return QMetaObject::invokeMethod(scene, "selectPage", Q_RETURN_ARG(QVariant, selected),
                    Q_ARG(QVariant, QVariant(id))) && selected.toBool();
            };
            check(current(a) == "page-a" && current(b) == "page-a", "both source pages independently loaded");

            for (const auto *id : {"disabled-legacy", "malformed-enabled", "disabled-structured"}) {
                auto *disabled = b->findChild<QObject *>(id);
                check(disabled && QMetaObject::invokeMethod(disabled, "actionTriggered"),
                    qPrintable(QString::fromLatin1(id) + ": actual disabled widget signal"));
            }
            check(current(a) == "page-a" && current(b) == "page-a" && executing.isEmpty() && failed.isEmpty(),
                "disabled and malformed enabled settings register no action");

            QObject *sourceA = a->findChild<QObject *>("left");
            QObject *sourceB = b->findChild<QObject *>("left");
            check(sourceA && sourceB, "both same-ID real widgets loaded");
            check(sourceB && QMetaObject::invokeMethod(sourceB, "actionTriggered"),
                "scene B real action click");
            QTest::qWait(100);
            check(current(b) == "page-c" && current(a) == "page-a" && executed.count() == 1
                && executed.last().value(0) == stableId,
                "scene B first click navigates only B; stable model ID remains in audit");
            check(sourceA && QMetaObject::invokeMethod(sourceA, "actionTriggered"),
                "scene A real action click after B unload");
            QTest::qWait(100);
            check(current(a) == "page-c" && current(b) == "page-c" && executed.count() == 2
                && executed.last().value(0) == stableId && failed.isEmpty(),
                "scene A still navigates after B retired registrations");

            check(select(a, "page-a") && select(b, "page-a"), "both scenes reopen source page");
            QTest::qWait(100);
            sourceA = a->findChild<QObject *>("left");
            sourceB = b->findChild<QObject *>("left");
            // Explicit same stable ID twice on one source represents separate
            // accepted instances, never a silently rejected/aliased action.
            const QVariantMap duplicate1{{"id", "same-legacy-id"}, {"type", "switchPage"}, {"pageId", "page-c"}};
            const QVariantMap duplicate2{{"id", "same-legacy-id"}, {"type", "switchPage"}, {"pageId", "page-a"}};
            const auto handles = executor.registerScopedActions({duplicate1, duplicate2}, sourceA);
            check(handles.size() == 2 && handles[0] != handles[1],
                "same-source repeated old ID gets independent ephemeral registration handles");
            if (handles.size() == 2 && sourceB && sourceA) {
                const int before = executed.count();
                executor.executeScopedAction(handles[0], sourceB);
                executor.executeAction(handles[0]);
                check(failed.count() == 2 && executed.count() == before
                    && current(a) == "page-a" && current(b) == "page-a",
                    "wrong-source and source-less execution cannot use scoped handle");
                // A second accepted manual handle must not alias the first
                // even when persisted IDs coincide.
                executor.executeScopedAction(handles[1], sourceA);
                QTest::qWait(100);
                check(current(a) == "page-a" && current(b) == "page-a"
                    && executed.count() == before + 1 && executed.last().value(0) == "same-legacy-id",
                    "second same-ID handle runs its own target and keeps business audit ID");
                delete a;
                a = nullptr;
                QTest::qWait(50);
                executor.executeScopedAction(handles[0], sourceB);
                check(failed.count() == 3 && current(b) == "page-a",
                    "retired scene handle cannot navigate surviving scene");
                check(QMetaObject::invokeMethod(sourceB, "actionTriggered"), "surviving B still has valid real registration");
                QTest::qWait(100);
                check(current(b) == "page-c" && executed.count() == before + 2
                    && executed.last().value(0) == stableId,
                    "unloading A never removes B registration for shared stable ID");
            }
            bool allNavigation = true;
            for (const auto &event : executing)
                allNavigation = allNavigation && event.value(1).toString() == "switchPage";
            check(allNavigation, "all executed actions remain isolated navigation; no field controls");
        }
        delete a;
        delete b;
    }

    // Legacy nested params and parameters use Runtime's actual precedence,
    // not just the visually updated top-level pageId. Test a real file, a new
    // Controller and dispatcher click for every historical target spelling.
    {
        const QString legacyPath = temp.filePath("legacy-navigation.hy");
        const QVariantMap keptAction{{"type", "setProperty"}, {"property", "visible"}, {"value", true}};
        struct LegacyPageNavigationCase { QString id; QVariantMap spec; bool list; };
        const QList<LegacyPageNavigationCase> cases{
            {"nested-params", {{"type", "switchPage"}, {"pageId", "page-c"},
                {"params", QVariantMap{{"pageId", "page-b"}, {"title", "keep-param"}}},
                {"parameters", QVariantMap{{"pageId", "page-a"}, {"marker", "inactive"}}}}, false},
            {"nested-parameters", {{"type", "navigate"}, {"pageId", "page-c"},
                {"params", QVariantMap{}},
                {"parameters", QVariantMap{{"pageId", "page-b"}, {"title", "keep-parameter"}}}}, true},
            {"alias-page", {{"type", "switchPage"}, {"params", QVariantMap{{"page", "page-b"}}}}, false},
            {"alias-target", {{"type", "switchPage"}, {"targetPageId", "page-b"}}, false},
            {"alias-name", {{"type", "switchPage"}, {"pageName", "page-b"}}, false}
        };
        QString legacyId;
        {
            ProjectDocumentController legacyWriter;
            legacyId = legacyWriter.createProject("Legacy", "AC02", "designer").value("projectId").toString();
            QVariantList widgets;
            for (const auto &c : cases) {
                auto w = widget(c.id);
                w["actions"] = QVariantMap{{"actionTriggered", c.list ? QVariant(QVariantList{c.spec}) : QVariant(c.spec)},
                                           {"other", keptAction}};
                widgets.append(w);
            }
            auto malformed = widget("legacy-malformed");
            malformed["actions"] = QVariantMap{{"actionTriggered", QVariantList{
                QVariantMap{}, QVariantMap{{"pageId", "page-c"}}, QVariantMap{{"type", "unknownAction"}},
                QVariantList{QVariantMap{{"type", "switchPage"}, {"pageId", "page-c"}}},
                QStringLiteral("not-an-action")}}};
            widgets.append(malformed);
            check(legacyWriter.beginEditing(QVariantMap{{"project", QVariantMap{
                {"projectId", legacyId}, {"name", "Legacy"}, {"status", "Draft"}, {"entryPageId", "page-a"},
                {"pages", QVariantList{page("page-a", widgets), page("page-b", {}), page("page-c", {})}}}}}),
                "legacy test document admitted through real Controller");
            for (const auto &c : cases) {
                check(targetOf(context(legacyWriter, legacyId, c.id)) == "page-b",
                    qPrintable(c.id + ": context reads actual old Runtime target"));
                check(legacyWriter.editPageNavigationAction(legacyId, c.id, "actionTriggered", "page-c", false,
                    legacyWriter.editingRevision()), qPrintable(c.id + ": edit target through real Controller"));
            }
            check(legacyWriter.saveEditingProject(legacyPath), "nested/alias legacy edits saved");
        }
        ProjectDocumentController legacyReader;
        check(legacyReader.beginEditing(legacyReader.loadProject(legacyPath)), "nested/alias legacy document independently reopens");
        for (int i = 0; i < cases.size(); ++i) {
            const auto &c = cases[i];
            const auto w = currentWidget(legacyReader, 0, i);
            const auto actions = w.value("actions").toMap();
            const auto raw = actions.value("actionTriggered");
            const auto spec = c.list ? raw.toList().value(0).toMap() : raw.toMap();
            check(targetOf(context(legacyReader, legacyId, c.id)) == "page-c",
                qPrintable(c.id + ": persisted new target readback"));
            check(w.value("actionModels").toList().isEmpty() && actions.value("other") == keptAction
                && (raw.metaType().id() == (c.list ? QMetaType::QVariantList : QMetaType::QVariantMap)),
                qPrintable(c.id + ": other action and map/list shape preserved"));
            if (c.id == "nested-params")
                check(spec.value("params").toMap().value("title") == "keep-param"
                    && spec.value("parameters").toMap() == c.spec.value("parameters").toMap(),
                    "params precedence preserves non-target and inactive parameters");
            if (c.id == "nested-parameters")
                check(spec.value("parameters").toMap().value("title") == "keep-parameter",
                    "parameters non-target field preserved");
        }
        WidgetFactory catalog;
        ActionExecutor executor;
        QSignalSpy executed(&executor, &ActionExecutor::actionExecuted);
        QSignalSpy failed(&executor, &ActionExecutor::actionFailed);
        QSignalSpy executing(&executor, &ActionExecutor::actionExecuting);
        QQmlEngine engine;
        engine.addImportPath("qrc:/");
        engine.rootContext()->setContextProperty("widgetFactory", &catalog);
        engine.rootContext()->setContextProperty("actionExecutor", &executor);
        QQmlComponent component(&engine, QUrl("qrc:/apps/runtime/qml/app/HyRuntimeScene.qml"));
        QObject *scene = component.create();
        check(scene != nullptr, "legacy Runtime scene loaded");
        if (scene) {
            check(scene->setProperty("projectDocument", legacyReader.editingDocument()),
                "Legacy Runtime receives actual reopened file projection");
            QTest::qWait(50);
            QMetaObject::invokeMethod(scene, "updateCurrentPage");
            QTest::qWait(100);
            for (const auto &c : cases) {
                QVariant selected;
                QMetaObject::invokeMethod(scene, "selectPage", Q_RETURN_ARG(QVariant, selected),
                    Q_ARG(QVariant, QVariant("page-a")));
                QTest::qWait(50);
                QObject *entry = scene->findChild<QObject *>(c.id);
                const int before = executed.count();
                const int beforeFailed = failed.count();
                check(entry && QMetaObject::invokeMethod(entry, "actionTriggered"),
                    qPrintable(c.id + ": real Runtime action signal invoked"));
                QTest::qWait(50);
                check(scene->property("currentPageId").toString() == "page-c"
                    && executed.count() == before + 1 && failed.count() == beforeFailed,
                    qPrintable(c.id + ": Runtime selects NEW page-c after reopening legacy project"));
            }
            check(failed.isEmpty(), "no legacy shape reports execution failure");
            bool onlyNavigation = executing.count() == cases.size();
            for (const auto &event : executing)
                onlyNavigation = onlyNavigation && event.value(1).toString() == "switchPage";
            check(onlyNavigation, "all five actual legacy execution records are switchPage only");
            QVariant selected;
            QMetaObject::invokeMethod(scene, "selectPage", Q_RETURN_ARG(QVariant, selected),
                Q_ARG(QVariant, QVariant("page-a")));
            QTest::qWait(50);
            QObject *bad = scene->findChild<QObject *>("legacy-malformed");
            const int beforeBad = executing.count();
            check(bad && QMetaObject::invokeMethod(bad, "actionTriggered"),
                "actual malformed legacy component clicked");
            QTest::qWait(50);
            check(scene->property("currentPageId").toString() == "page-a"
                && executing.count() == beforeBad && failed.isEmpty(),
                "malformed list elements cannot register or dispatch metadata default writeTag");
            delete scene;
        }
    }
    // Target/editor guards on exact production mutation helper.
    using namespace huayan::designer::pageaction;
    QVariantMap unsafe{{"actionModels", QVariantList{
        QVariantMap{{"id", "control"}, {"trigger", "actionTriggered"}, {"type", "writeTag"}}}}};
    const auto beforeUnsafe = unsafe;
    QString error;
    check(!edit(unsafe, "actionTriggered", "page-c", false, error) && unsafe == beforeUnsafe,
          "cannot overwrite control action with navigation");
    QVariantMap fallback{{"actionModels", QVariantList{
        QVariantMap{{"id", "navigation"}, {"trigger", "actionTriggered"}, {"type", "switchPage"},
                     {"parameters", QVariantMap{{"pageId", "page-c"}}}}}},
        {"actions", QVariantMap{{"hidden", QVariantMap{{"type", "writeTag"}}}}}};
    const auto beforeFallback = fallback;
    check(!edit(fallback, "actionTriggered", "", true, error) && fallback == beforeFallback,
        "cannot reactivate legacy control action by removing last structured model");
    check(selectItem({page("a", {widget("same")}), page("b", {widget("same")})}, "same").page == -1,
        "ambiguous source rejected");
    check(!uniquePage({page("a", {}), page("a", {})}, "a"), "ambiguous target rejected");
    check(selectItem({page("a", {widget("same"), widget("same")})}, "same", "a").page == -1,
        "same owner page duplicate remains rejected");
    check(selectItem({page("a", {widget("same")}), page("a", {})}, "same", "a").page == -1,
        "duplicate source page remains rejected");
    return failures ? 1 : 0;
}
