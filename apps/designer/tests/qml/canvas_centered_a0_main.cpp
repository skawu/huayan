// #132: actual R4 A0 feature shell, real Controller, true Qt pointer input.
// No legacy-shell UX tests or save/reopen acceptance are part of this slice.
#include "engineering_helpers.h"
#include <QJSValue>
#include <QQuickItem>
#include <QSignalSpy>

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
}

int main(int argc, char** argv)
{
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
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
