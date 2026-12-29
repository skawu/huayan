// #1177 canvas editor contract: exact chosen component type, failed insertion,
// mixed-size industrial kit layout and single-step undo.
// Evidence level: QML METHOD-LEVEL in Qt offscreen, NOT human GUI acceptance.
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QQmlContext>
#include <QMetaObject>
#include <QObject>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QFile>
#include <QStandardPaths>
#include <QTest>
#include <cstdio>
#include "projectdocumentcontroller.h"

namespace {
int failures = 0;
void check(bool ok, const char* label) {
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", label);
    if (!ok) ++failures;
}
QObject* canvasOf(QObject* root) {
    auto* host = root->findChild<QObject*>(QStringLiteral("pageHost"));
    return host ? host->property("item").value<QObject*>() : nullptr;
}
QVariantList widgets(QObject* canvas) {
    return canvas ? canvas->property("canvasWidgets").toList() : QVariantList{};
}
bool insert(QObject* canvas, const QVariantMap& info, int x, int y, bool& invoked) {
    QVariant result;
    invoked = QMetaObject::invokeMethod(canvas, "insertCanvasComponent",
        Q_RETURN_ARG(QVariant, result),
        Q_ARG(QVariant, QVariant(info)), Q_ARG(QVariant, QVariant(x)),
        Q_ARG(QVariant, QVariant(y)));
    return invoked && result.toBool();
}
void undo(QObject* canvas) {
    QMetaObject::invokeMethod(canvas, "undo");
}
}
int main(int argc, char** argv) {
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    const QString source = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    const QString copy = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-canvas-insert-contract.hy");
    QFile::remove(copy);
    if (!QFile::copy(source, copy)) {
        check(false, "copy canonical engineering fixture");
        return 1;
    }
    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    QObject::connect(&engine, &QQmlEngine::warnings,
        [](const QList<QQmlError> &warnings) {
            for (const QQmlError &error : warnings)
                std::fprintf(stderr, "QML-ERROR: %s\n", qPrintable(error.toString()));
        });
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        check(false, "real production QML shell loaded");
        return 1;
    }
    QObject* shell = engine.rootObjects().constFirst();
    QMetaObject::invokeMethod(shell, "openProjectAt", Q_ARG(QVariant, QVariant(copy)));
    QMetaObject::invokeMethod(shell, "activatePage",
        Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
    QTest::qWait(700);
    QObject* canvas = canvasOf(shell);
    if (!canvas) {
        check(false, "canvas canvas instantiated");
        return 1;
    }
    const int original = widgets(canvas).size();
    check(shell->property("projectReady").toBool(), "canonical project is open");
    // Actual canvas method consumes the shared catalog decision. A missing or
    // unrecognized source/version is never an invitation to modify the project.
    const auto catalogComponents = controller.assetCatalog().value(QStringLiteral("components")).toList();
    check(!catalogComponents.isEmpty(), "installed component catalog available");
    if (!catalogComponents.isEmpty()) {
        const auto component = catalogComponents.first().toMap();
        QVariantMap probe{{QStringLiteral("assetId"), component.value(QStringLiteral("id"))},
            {QStringLiteral("sourceVersion"), component.value(QStringLiteral("version"))},
            {QStringLiteral("assetSource"), QStringLiteral("installed")}};
        const auto state = [&](const QVariantMap& widget) {
            QVariant out;
            const bool called = QMetaObject::invokeMethod(canvas, "componentVersionDecision",
                Q_RETURN_ARG(QVariant, out), Q_ARG(QVariant, QVariant(widget)));
            return called ? out.toMap().value(QStringLiteral("state")).toString() : QString{};
        };
        check(state(probe) == QStringLiteral("current"), "locked installed version resolves uniquely");
        if (component.contains(QStringLiteral("propertySchema"))) {
            probe.insert(QStringLiteral("type"), component.value(QStringLiteral("type")));
            probe.insert(QStringLiteral("fromAssetCatalog"), true);
            QVariant exactProps;
            check(QMetaObject::invokeMethod(shell, "instancePropertySchema",
                      Q_RETURN_ARG(QVariant, exactProps), Q_ARG(QVariant, QVariant(probe)))
                      && exactProps.toList() == component.value(QStringLiteral("propertySchema")).toList(),
                  "locked inspector uses exact verified definition");
            probe.insert(QStringLiteral("sourceVersion"), QStringLiteral("unavailable-version"));
            QVariant missingProps;
            check(QMetaObject::invokeMethod(shell, "instancePropertySchema",
                      Q_RETURN_ARG(QVariant, missingProps), Q_ARG(QVariant, QVariant(probe)))
                      && missingProps.toList().isEmpty(),
                  "missing locked version does not borrow property metadata by type");
        }
        probe.insert(QStringLiteral("sourceVersion"), QString{});
        check(state(probe) == QStringLiteral("unlocked"), "historical unversioned asset is not marked synchronized");
        probe.insert(QStringLiteral("sourceVersion"), component.value(QStringLiteral("version")));
        probe.insert(QStringLiteral("assetSource"), QStringLiteral("unknown"));
        check(state(probe) == QStringLiteral("blocked"), "unknown asset source cannot upgrade");
    }

    // An explicit built-in Text choice must never be rotated to Button/Gauge.
    bool invoked = false;
    const QVariantMap chosen{{QStringLiteral("type"), QStringLiteral("Text")},
        {QStringLiteral("displayName"), QStringLiteral("Typed Text")}};
    const QVariantMap beforeText = controller.editingDocument();
    check(insert(canvas, chosen, 64, 96, invoked) && invoked, "explicit Text insert accepted");
    const QVariantList afterText = widgets(canvas);
    check(afterText.size() == original + 1, "one chosen widget inserted");
    if (afterText.size() == original + 1) {
        check(afterText.last().toMap().value(QStringLiteral("type")).toString()
            == QStringLiteral("Text"), "inserted type equals requested Text");

        // Version-pinning is user-visible engineering state. Exercise the
        // actual canvas serialization boundary, not a test-only JSON mapper.
        QVariantList pinned = afterText;
        QVariantMap last = pinned.last().toMap();
        last.insert(QStringLiteral("sourceVersion"), QStringLiteral("2.4.1"));
        last.insert(QStringLiteral("inherit"), false);
        QVariantMap portedConnection;
        portedConnection.insert(QStringLiteral("id"), QStringLiteral("conn-port-test"));
        portedConnection.insert(QStringLiteral("fromId"), QStringLiteral("w-from"));
        portedConnection.insert(QStringLiteral("toId"), QStringLiteral("w-to"));
        portedConnection.insert(QStringLiteral("fromPort"), QStringLiteral("out"));
        portedConnection.insert(QStringLiteral("toPort"), QStringLiteral("in"));
        QVariantList portedConnections;
        portedConnections.append(portedConnection);
        last.insert(QStringLiteral("connections"), portedConnections);
        last.insert(QStringLiteral("objectRef"), QStringLiteral("obj.port.test"));
        pinned[pinned.size() - 1] = last;
        QVariant savedProjection;
        const bool serialized = QMetaObject::invokeMethod(canvas, "projectItemsForWidgets",
            Q_RETURN_ARG(QVariant, savedProjection), Q_ARG(QVariant, QVariant(pinned)));
        check(serialized, "canvas canonical item projection method available");
        const QVariantList savedItems = savedProjection.toList();
        check(savedItems.size() == original + 1,
              "canonical projection keeps inserted widget count");
        if (savedItems.size() == original + 1) {
            const QVariantMap saved = savedItems.last().toMap();
            check(saved.value(QStringLiteral("sourceVersion")).toString()
                    == QStringLiteral("2.4.1"),
                  "canonical projection preserves component sourceVersion");
            check(saved.contains(QStringLiteral("inherit"))
                    && !saved.value(QStringLiteral("inherit")).toBool(),
                  "canonical projection preserves inherit=false version pin");
            const QVariantList savedConnections = saved.value(QStringLiteral("connections")).toList();
            check(savedConnections.size() == 1
                    && savedConnections.first().toMap().value(QStringLiteral("fromPort")).toString()
                        == QStringLiteral("out")
                    && savedConnections.first().toMap().value(QStringLiteral("toPort")).toString()
                        == QStringLiteral("in"),
                  "canonical projection preserves port-level process connection");

            // mapItems initializes the binding overlay. This synthetic projection
            // is not a user edit, so retain the original overlay for history checks.
            QVariant originalOverlay;
            const bool overlayCaptured = QMetaObject::invokeMethod(canvas, "kitBindingSnapshot",
                Q_RETURN_ARG(QVariant, originalOverlay));
            QVariant mapped;
            const bool remapped = QMetaObject::invokeMethod(canvas, "mapItems",
                Q_RETURN_ARG(QVariant, mapped), Q_ARG(QVariant, QVariant(savedItems)));
            const QVariantList mappedItems = mapped.toList();
            check(remapped && !mappedItems.isEmpty()
                    && mappedItems.last().toMap().value(QStringLiteral("objectRef")).toString()
                        == QStringLiteral("obj.port.test")
                    && mappedItems.last().toMap().value(QStringLiteral("connections")).toList().size() == 1,
                  "reload maps objectRef and port-level connections back into canvas model");
            check(overlayCaptured && QMetaObject::invokeMethod(canvas, "restoreHistoryBindingProjection",
                Q_ARG(QVariant, originalOverlay)), "synthetic mapping leaves editing overlay unchanged");
        }
    }

    if (afterText.size() == original + 1) {
        const QVariantMap insertedText = controller.editingDocument();
        const QVariantMap textItem = widgets(canvas).value(original).toMap();
        QVariant moveResult;
        const bool moved = QMetaObject::invokeMethod(canvas, "updateWidgetPos",
            Q_RETURN_ARG(QVariant, moveResult),
            Q_ARG(QVariant, QVariant(original)),
            Q_ARG(QVariant, QVariant(textItem.value(QStringLiteral("x")).toInt() + 48)),
            Q_ARG(QVariant, QVariant(textItem.value(QStringLiteral("y")).toInt() + 48)));
        const QVariantMap movedText = controller.editingDocument();
        check(moved && moveResult.toBool() && movedText != insertedText,
              "ordinary insertion followed by movement commits both edits");
        undo(canvas);
        check(controller.editingDocument() == insertedText,
              "ordinary move undo restores exact insertion");
        undo(canvas);
        check(controller.editingDocument() == beforeText && widgets(canvas).size() == original,
              "consecutive undo restores original without inventing binding entries");
        QMetaObject::invokeMethod(canvas, "redo");
        check(controller.editingDocument() == insertedText, "ordinary insertion redo is exact");
        QMetaObject::invokeMethod(canvas, "redo");
        check(controller.editingDocument() == movedText, "ordinary movement redo is exact");

        const QString textId = textItem.value(QStringLiteral("id")).toString();
        const int savedX = controller.editingItem(textId).value(QStringLiteral("x")).toInt();
        check(controller.updateEditingItem(textId, QVariantMap{{QStringLiteral("x"), savedX + 12}}),
              "independent canonical edit establishes a conflict");
        const QVariantMap changed = controller.editingDocument();
        const QVariantList changedView = widgets(canvas);
        const bool couldUndo = canvas->property("canUndo").toBool();
        const bool couldRedo = canvas->property("canRedo").toBool();
        QVariant rejected;
        const bool rejectInvoked = QMetaObject::invokeMethod(canvas, "undo", Q_RETURN_ARG(QVariant, rejected));
        check(rejectInvoked && !rejected.toBool()
              && controller.editingDocument() == changed && widgets(canvas) == changedView
              && canvas->property("canUndo").toBool() == couldUndo
              && canvas->property("canRedo").toBool() == couldRedo,
              "conflicted undo changes neither authority, view nor history");
        check(controller.updateEditingItem(textId, QVariantMap{{QStringLiteral("x"), savedX}})
              && controller.editingDocument() == movedText, "fixture restores exact pre-conflict state");
        undo(canvas);
        undo(canvas);
    }
    check(controller.editingDocument() == beforeText && widgets(canvas).size() == original,
          "ordinary history restores original engineering document");

    // Locked-version assets resolve by assetId + sourceVersion, not by current
    // catalog/type or an explicit URI smuggled into the instance.
    QVariantMap lockedValve{
        {QStringLiteral("fromAssetCatalog"), true},
        {QStringLiteral("assetId"), QStringLiteral("component.industrial.valve")},
        {QStringLiteral("sourceVersion"), QStringLiteral("0.1.0")},
        {QStringLiteral("inherit"), true}};
    QVariant lockedResult;
    const bool lockedInvoked = QMetaObject::invokeMethod(canvas, "resolveAssetEntry",
        Q_RETURN_ARG(QVariant, lockedResult), Q_ARG(QVariant, QVariant(lockedValve)));
    const QVariantMap lockedEntry = lockedResult.toMap();
    check(lockedInvoked
            && lockedEntry.value(QStringLiteral("designer")).toString().contains(QStringLiteral("HyIndustrialValvePreview"))
            && lockedEntry.value(QStringLiteral("resolvedVersion")).toString() == QStringLiteral("0.1.0"),
          "exact installed asset version resolves to its own designer entry");

    QVariantMap missingVersion = lockedValve;
    missingVersion.insert(QStringLiteral("sourceVersion"), QStringLiteral("9.9.9"));
    missingVersion.insert(QStringLiteral("designerEntryUri"), QStringLiteral("qrc:/new-version.qml"));
    QVariant missingResult;
    QMetaObject::invokeMethod(canvas, "resolveAssetEntry",
        Q_RETURN_ARG(QVariant, missingResult), Q_ARG(QVariant, QVariant(missingVersion)));
    check(missingResult.toMap().value(QStringLiteral("designer")).toString().isEmpty()
            && canvas->property("lastAssetResolutionError").toString().contains(QStringLiteral("9.9.9")),
          "missing locked version is diagnosed, not replaced by a current or explicit URI");

    QVariantMap missingId = lockedValve;
    missingId.remove(QStringLiteral("assetId"));
    missingId.insert(QStringLiteral("designerEntryUri"), QStringLiteral("qrc:/stale.qml"));
    QVariant missingIdResult;
    QMetaObject::invokeMethod(canvas, "resolveAssetEntry",
        Q_RETURN_ARG(QVariant, missingIdResult), Q_ARG(QVariant, QVariant(missingId)));
    check(missingIdResult.toMap().value(QStringLiteral("designer")).toString().isEmpty()
            && canvas->property("lastAssetResolutionError").toString().contains(QStringLiteral("不可解析")),
          "locked installed asset without assetId is rejected, not served from cached URI");

    const QVariantMap userComponent{
        {QStringLiteral("id"), QStringLiteral("test.component.user")},
        {QStringLiteral("name"), QStringLiteral("工程内组件")},
        {QStringLiteral("version"), QStringLiteral("1.0.0")},
        {QStringLiteral("type"), QStringLiteral("TestUserComponent")},
        {QStringLiteral("designerEntryUri"), QStringLiteral("qrc:/huayan/designer/components/HyPumpPreview.qml")},
        {QStringLiteral("runtimeEntryUri"), QStringLiteral("qrc:/huayan/runtime/components/HyPumpRuntime.qml")}};
    check(controller.saveUserComponentType(userComponent),
          "project-defined user component is saved in the user catalog");
    QVariantMap userWidget{
        {QStringLiteral("fromAssetCatalog"), true},
        {QStringLiteral("assetSource"), QStringLiteral("project")},
        {QStringLiteral("assetId"), QStringLiteral("test.component.user")},
        {QStringLiteral("sourceVersion"), QStringLiteral("1.0.0")},
        {QStringLiteral("designerEntryUri"), userComponent.value(QStringLiteral("designerEntryUri"))},
        {QStringLiteral("runtimeEntryUri"), userComponent.value(QStringLiteral("runtimeEntryUri"))}};
    QVariant userResult;
    QMetaObject::invokeMethod(canvas, "resolveAssetEntry",
        Q_RETURN_ARG(QVariant, userResult), Q_ARG(QVariant, QVariant(userWidget)));
    check(userResult.toMap().value(QStringLiteral("designer")).toString()
            == userComponent.value(QStringLiteral("designerEntryUri")).toString(),
          "project-defined component keeps its own inheritance path under locked versions");
    userWidget.remove(QStringLiteral("assetSource"));
    QVariant legacyUserResult;
    QMetaObject::invokeMethod(canvas, "resolveAssetEntry",
        Q_RETURN_ARG(QVariant, legacyUserResult), Q_ARG(QVariant, QVariant(userWidget)));
    check(legacyUserResult.toMap().value(QStringLiteral("designer")).toString()
            == userComponent.value(QStringLiteral("designerEntryUri")).toString(),
          "legacy user component without source marker is inferred from the project catalog");

    QVariantMap installedOnlyInUser = userWidget;
    installedOnlyInUser.insert(QStringLiteral("assetSource"), QStringLiteral("installed"));
    QVariant installedOnlyResult;
    QMetaObject::invokeMethod(canvas, "resolveAssetEntry",
        Q_RETURN_ARG(QVariant, installedOnlyResult), Q_ARG(QVariant, QVariant(installedOnlyInUser)));
    check(installedOnlyResult.toMap().value(QStringLiteral("designer")).toString().isEmpty()
            && !installedOnlyResult.toMap().value(QStringLiteral("error")).toString().isEmpty(),
          "installed source does not borrow a same-id definition from the project catalog");

    auto hasStatusDefault = [&](const QString& version) {
        QVariantMap installed{
            {QStringLiteral("id"), QStringLiteral("version-pin-item")},
            {QStringLiteral("type"), QStringLiteral("IndustrialMetricCard")},
            {QStringLiteral("x"), 10}, {QStringLiteral("y"), 10},
            {QStringLiteral("width"), 240}, {QStringLiteral("height"), 120},
            {QStringLiteral("fromAssetCatalog"), true},
            {QStringLiteral("assetSource"), QStringLiteral("installed")},
            {QStringLiteral("assetId"), QStringLiteral("component.industrial.metric-card")},
            {QStringLiteral("componentType"), QStringLiteral("IndustrialMetricCard")},
            {QStringLiteral("sourceVersion"), version},
            {QStringLiteral("inherit"), true},
            {QStringLiteral("bindingModels"), QVariantList{}}};
        QVariant mappedOne;
        QMetaObject::invokeMethod(canvas, "mapItems",
            Q_RETURN_ARG(QVariant, mappedOne),
            Q_ARG(QVariant, QVariant(QVariantList{installed})));
        const QVariantList mappedList = mappedOne.toList();
        if (mappedList.isEmpty()) return false;
        for (const QVariant& bm : mappedList.first().toMap()
                .value(QStringLiteral("bindingModels")).toList()) {
            const QVariantMap b = bm.toMap();
            if (b.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("status")
                    && b.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("motor_status")
                    && !b.value(QStringLiteral("id")).toString().isEmpty()
                    && b.value(QStringLiteral("sourceType")).toString() == QStringLiteral("tag"))
                return true;
        }
        return false;
    };
    check(hasStatusDefault(QStringLiteral("0.1.0")),
          "same-version installed asset still inherits formal type defaults");
    check(!hasStatusDefault(QStringLiteral("9.9.9")),
          "version-mismatched installed asset does not silently inherit current defaults");

    QVariantMap malformed;
    malformed.insert(QStringLiteral("displayName"), QStringLiteral("No type"));
    check(!insert(canvas, malformed, 10, 20, invoked) && invoked,
          "missing type fails closed");
    check(widgets(canvas).size() == original, "invalid insert leaves widgets unchanged");
    check(canvas->property("statusIsError").toBool(),
          "invalid insert is visibly reported as an error");

    const QVariantMap nonexistentKit{
        {QStringLiteral("fromAssetKit"), true},
        {QStringLiteral("id"), QStringLiteral("missing-kit")},
        {QStringLiteral("version"), QStringLiteral("0.1.0")}};
    const QVariantMap beforeInvalid = controller.editingDocument();
    check(!insert(canvas, nonexistentKit, 10, 20, invoked) && invoked,
          "unknown canonical kit rejected");
    check(widgets(canvas).size() == original && controller.editingDocument() == beforeInvalid,
          "absent kit cannot change canvas or authority");
    check(canvas->property("statusIsError").toBool() &&
          canvas->property("statusText").toString().contains(QStringLiteral("精确版本不可用")),
          "missing kit has precise rejection reason");

    const QVariantMap malformedKit{
        {QStringLiteral("fromAssetKit"), true},
        {QStringLiteral("componentIds"), QVariantList{QVariant(17)}}};
    check(!insert(canvas, malformedKit, 10, 20, invoked) && invoked,
          "unversioned fabricated kit rejected");
    check(controller.editingDocument() == beforeInvalid,
          "malformed kit cannot create a partial engineering edit");

    // Use the actual installed catalog rather than treating an arbitrary
    // drag payload as an authoritative kit. The preview is not a commit.
    const QVariantMap catalog = controller.assetCatalog();
    const QVariantList assets = catalog.value(QStringLiteral("components")).toList();
    const QVariantList canonicalKits = catalog.value(QStringLiteral("kits")).toList();
    check(assets.size() >= 3 && !canonicalKits.isEmpty(), "canonical catalog exposes assets and kits");
    QVariantMap kit;
    bool legacyMetadata = false;
    for (const QVariant &v : canonicalKits) {
        const QVariantMap k = v.toMap();
        if (k.value(QStringLiteral("id")).toString() == QStringLiteral("kit.conveyor.monitoring-readonly"))
            kit = k;
        if (!k.value(QStringLiteral("alarmRules")).toList().isEmpty() &&
            !k.value(QStringLiteral("trendConfigs")).toList().isEmpty() &&
            !k.value(QStringLiteral("componentVersions")).toList().isEmpty() &&
            !k.value(QStringLiteral("version")).toString().isEmpty() &&
            !k.value(QStringLiteral("tagTemplates")).toList().isEmpty()) legacyMetadata = true;
    }
    check(legacyMetadata, "legacy kit version and rule metadata preserved");
    check(!kit.isEmpty(), "installed read-only transport kit available");
    if (!kit.isEmpty()) {
        const QVariantMap beforeKit = controller.editingDocument();
        const auto tagsOf = [](const QVariantMap &document) {
            return document.value(QStringLiteral("project")).toMap()
                .value(QStringLiteral("tags")).toList();
        };
        const int initialTagCount = tagsOf(beforeKit).size();
        kit.insert(QStringLiteral("fromAssetKit"), true);
        // The method return is false because confirmation has not committed.
        check(!insert(canvas, kit, 80, 120, invoked) && invoked,
              "kit opens an explicit confirmation instead of immediately mutating");
        check(controller.editingDocument() == beforeKit && widgets(canvas).size() == original,
              "kit preview has no side effects");
        QObject* dialog = canvas->findChild<QObject*>(QStringLiteral("canvasKitInsertDialog"));
        QObject* name = canvas->findChild<QObject*>(QStringLiteral("canvasKitInstanceName"));
        check(dialog && name, "kit confirmation and instance name are available");
        if (dialog && name) {
            name->setProperty("text", QStringLiteral("transport-test-01"));
            check(QMetaObject::invokeMethod(dialog, "accept"), "confirm kit insertion");
            QTest::qWait(100);
            const QVariantList placed = widgets(canvas);
            check(placed.size() == original + 2, "canonical kit creates two devices");
            if (placed.size() == original + 2) {
                const QVariantMap a = placed.at(original).toMap();
                const QVariantMap b = placed.at(original + 1).toMap();
                check(b.value(QStringLiteral("x")).toInt() >=
                      a.value(QStringLiteral("x")).toInt() + a.value(QStringLiteral("w")).toInt() + 24,
                      "kit grid avoids overlapping mixed-size assets");
                const QString group = a.value(QStringLiteral("groupId")).toString();
                check(!group.isEmpty() && group == b.value(QStringLiteral("groupId")).toString(),
                      "kit members share a stable group identity");
                check(a.value(QStringLiteral("assetId")).toString() == QStringLiteral("component.industrial.belt-conveyor") &&
                      b.value(QStringLiteral("assetId")).toString() == QStringLiteral("component.industrial.motor") &&
                      !a.value(QStringLiteral("designerEntryUri")).toString().isEmpty() &&
                      !b.value(QStringLiteral("runtimeEntryUri")).toString().isEmpty(),
                      "kit keeps canonical device and entry identities");
                check(a.value(QStringLiteral("bindingModels")).toList().isEmpty() &&
                      b.value(QStringLiteral("bindingModels")).toList().isEmpty(),
                      "kit does not guess bindings to existing project tags");
            }
            const QVariantMap inserted = controller.editingDocument();
            const QVariantList tags = tagsOf(inserted);
            check(tags.size() == initialTagCount + 7, "all seven independent points created in the same operation");
            bool allPrefixed = tags.size() == initialTagCount + 7;
            for (int t = initialTagCount; t < tags.size(); ++t)
                allPrefixed = allPrefixed && tags.at(t).toMap().value(QStringLiteral("name")).toString()
                    .startsWith(QStringLiteral("transport-test-01."));
            check(allPrefixed, "point names belong to the explicit instance");
            check(shell->property("projectTags").toList().size() == tags.size(),
                  "kit points are immediately available to the binding selector");
            // A drag preview must not change the authority, revision, or history.
            const QVariantMap first = widgets(canvas).value(original).toMap();
            const QVariantMap second = widgets(canvas).value(original + 1).toMap();
            const QVariant firstId = first.value(QStringLiteral("id"));
            const int dragRevision = controller.editingRevision();
            QVariant dragResult;
            const auto beginDrag = [&]() {
                dragResult.clear();
                return QMetaObject::invokeMethod(canvas, "beginGroupDrag",
                    Q_RETURN_ARG(QVariant, dragResult), Q_ARG(QVariant, firstId)) && dragResult.toBool();
            };
            const auto previewDrag = [&](int dx, int dy) {
                dragResult.clear();
                return QMetaObject::invokeMethod(canvas, "previewGroupDrag",
                    Q_RETURN_ARG(QVariant, dragResult), Q_ARG(QVariant, QVariant(dx)),
                    Q_ARG(QVariant, QVariant(dy))) && dragResult.toBool();
            };
            check(beginDrag() && previewDrag(24, 36) && previewDrag(48, 60),
                  "group gesture can preview multiple pointer moves");
            check(controller.editingDocument() == inserted && controller.editingRevision() == dragRevision,
                  "group preview does not change engineering data or revision");
            check(QMetaObject::invokeMethod(canvas, "cancelGroupDrag"), "cancel group gesture");
            check(controller.editingDocument() == inserted && controller.editingRevision() == dragRevision,
                  "canceled group gesture leaves canonical state untouched");
            check(beginDrag() && previewDrag(48, 60), "second group gesture previews movement");
            dragResult.clear();
            check(QMetaObject::invokeMethod(canvas, "finishGroupDrag",
                      Q_RETURN_ARG(QVariant, dragResult)) && dragResult.toBool(),
                  "group release commits one successful operation");
            const QVariantList shifted = widgets(canvas);
            check(controller.editingRevision() == dragRevision + 1 &&
                  shifted.value(original).toMap().value(QStringLiteral("x")).toInt() ==
                      first.value(QStringLiteral("x")).toInt() + 48 &&
                  shifted.value(original + 1).toMap().value(QStringLiteral("y")).toInt() ==
                      second.value(QStringLiteral("y")).toInt() + 60 &&
                  tagsOf(controller.editingDocument()) == tags,
                  "release moves both members once and preserves independent points");
            const QVariantMap shiftedDocument = controller.editingDocument();
            undo(canvas);
            check(controller.editingDocument() == inserted, "one undo restores group gesture");
            QMetaObject::invokeMethod(canvas, "redo");
            check(controller.editingDocument() == shiftedDocument, "one redo restores group gesture");
            undo(canvas);
            check(controller.editingDocument() == inserted, "group history restores the original kit before ordinary edit");

            // Mix an ordinary geometry edit with the multi-domain kit history.
            const bool moved = QMetaObject::invokeMethod(canvas, "updateWidgetPos",
                Q_ARG(QVariant, QVariant(original)),
                Q_ARG(QVariant, QVariant(first.value(QStringLiteral("x")).toInt() + 48)),
                Q_ARG(QVariant, QVariant(first.value(QStringLiteral("y")).toInt() + 48)));
            const QVariantMap movedDocument = controller.editingDocument();
            check(moved && movedDocument != inserted, "ordinary geometry edit updates canonical authority");
            undo(canvas);
            check(controller.editingDocument() == inserted, "ordinary undo restores exact kit document, including field absence");
            undo(canvas);
            check(controller.editingDocument() == beforeKit && widgets(canvas).size() == original,
                  "mixed history undo removes the complete batch without changing other project data");
            QMetaObject::invokeMethod(canvas, "redo");
            check(controller.editingDocument() == inserted && widgets(canvas).size() == original + 2,
                  "single redo restores the exact batch identities");
            QMetaObject::invokeMethod(canvas, "redo");
            check(controller.editingDocument() == movedDocument, "ordinary redo restores exact edited document");
            undo(canvas);
            undo(canvas);
            check(controller.editingDocument() == beforeKit && widgets(canvas).size() == original,
                  "kit history leaves the original project available");
            check(shell->property("projectTags").toList().size() == initialTagCount,
                  "undo also removes kit points from the binding selector");
        }
    }
    // An object instance placed on the canvas must be a projection carrying
    // objectRef/memberRefs, not a blank card copied from a static catalog.
    const QVariantMap objectProjection{
        {QStringLiteral("type"), QStringLiteral("IndustrialPump")},
        {QStringLiteral("displayName"), QStringLiteral("P-101")},
        {QStringLiteral("objectRef"), QStringLiteral("obj.pump.101")},
        {QStringLiteral("objectName"), QStringLiteral("1# 排水泵")},
        {QStringLiteral("memberRefs"), QVariantList{QStringLiteral("pressure"), QStringLiteral("running")}}};
    check(insert(canvas, objectProjection, 380, 200, invoked) && invoked,
          "object projection inserts into canvas");
    const QVariantList objectWidgets = widgets(canvas);
    check(!objectWidgets.isEmpty()
          && objectWidgets.last().toMap().value(QStringLiteral("objectRef")).toString()
              == QStringLiteral("obj.pump.101")
          && objectWidgets.last().toMap().value(QStringLiteral("memberRefs")).toList().size() == 2,
          "canvas widget retains objectRef and memberRefs from model instance");
    undo(canvas);

    // Group / ungroup are engineering facts: groupSelection writes one stable
    // groupId to all selected widgets; ungroupSelection clears it without
    // touching geometry. These fail on the old implementation (no such methods).
    check(insert(canvas, chosen, 140, 160, invoked) && invoked,
          "group fixture: first widget inserted");
    const QVariantMap secondChosen{{QStringLiteral("type"), QStringLiteral("Text")},
        {QStringLiteral("displayName"), QStringLiteral("Second Text")}};
    check(insert(canvas, secondChosen, 260, 160, invoked) && invoked,
          "group fixture: second widget inserted");
    const QVariantList beforeGroup = widgets(canvas);
    const QVariantList groupIds{
        beforeGroup.at(beforeGroup.size() - 2).toMap().value(QStringLiteral("id")),
        beforeGroup.last().toMap().value(QStringLiteral("id"))};
    canvas->setProperty("selectedWidgetIds", groupIds);
    canvas->setProperty("multiSelect", true);
    QMetaObject::invokeMethod(canvas, "groupSelection");
    const QVariantList groupedNow = widgets(canvas);
    const QString groupValue = groupedNow.at(groupedNow.size() - 2).toMap()
        .value(QStringLiteral("groupId")).toString();
    check(!groupValue.isEmpty()
          && groupedNow.last().toMap().value(QStringLiteral("groupId")).toString() == groupValue,
          "groupSelection assigns one stable groupId to selection");
    QMetaObject::invokeMethod(canvas, "ungroupSelection");
    const QVariantList ungroupedNow = widgets(canvas);
    check(ungroupedNow.at(ungroupedNow.size() - 2).toMap()
              .value(QStringLiteral("groupId")).toString().isEmpty()
          && ungroupedNow.last().toMap().value(QStringLiteral("groupId")).toString().isEmpty(),
          "ungroupSelection clears groupId from selection");
    for (int guard = 0; guard < 6 && widgets(canvas).size() > original; ++guard)
        undo(canvas);  // group/ungroup also push undo snapshots
    check(widgets(canvas).size() == original,
          "group fixture undone before closed-project checks");

    // Create and bind a new kit, then save from the non-canvas workspace.
    // The newly inserted device is intentionally not in the old page cache.
    if (!kit.isEmpty()) {
        check(!insert(canvas, kit, 120, 140, invoked) && invoked, "open second kit confirmation");
        QObject* dialog = canvas->findChild<QObject*>(QStringLiteral("canvasKitInsertDialog"));
        QObject* name = canvas->findChild<QObject*>(QStringLiteral("canvasKitInstanceName"));
        if (dialog && name) {
            name->setProperty("text", QStringLiteral("transport-save-02"));
            check(QMetaObject::invokeMethod(dialog, "accept"), "insert second kit for binding journey");
            QTest::qWait(100);
            const QVariantMap conveyor = widgets(canvas).value(original).toMap();
            const QString conveyorId = conveyor.value(QStringLiteral("id")).toString();
            QMetaObject::invokeMethod(shell, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("bindings"))));
            QTest::qWait(150);
            shell->setProperty("selectedObjectId", conveyorId);
            const auto bindPoint = [&](const QString& suffix, const QString& property) {
                QVariant accepted;
                return QMetaObject::invokeMethod(shell, "bindTagToSelectedObject",
                    Q_RETURN_ARG(QVariant, accepted),
                    Q_ARG(QVariant, QVariant(QStringLiteral("transport-save-02.") + suffix)),
                    Q_ARG(QVariant, QVariant(property)), Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
                    Q_ARG(QVariant, QVariant())) && accepted.toBool();
            };
            check(!conveyorId.isEmpty() && bindPoint(QStringLiteral("belt.speed"), QStringLiteral("speed")),
                  "bind newly created independent belt speed point");
            check(QMetaObject::invokeMethod(shell, "runValidation") &&
                  shell->property("validationRan").toBool() && !shell->property("validationStale").toBool(),
                  "validation records current unsaved binding projection");
            check(bindPoint(QStringLiteral("belt.deviation"), QStringLiteral("deviation")) &&
                  shell->property("validationStale").toBool(),
                  "second binding edit invalidates validation even when already dirty");
            QVariant saveResult;
            check(QMetaObject::invokeMethod(shell, "saveActivePage", Q_RETURN_ARG(QVariant, saveResult)) &&
                  saveResult.toBool(), "save newly bound kit from bindings workspace");
            const QVariantList persisted = controller.editingItem(conveyorId)
                .value(QStringLiteral("bindingModels")).toList();
            const auto hasBinding = [](const QVariantList& values, const QString& target, const QString& source) {
                for (const QVariant& v : values) {
                    const QVariantMap b = v.toMap();
                    if (b.value(QStringLiteral("targetProperty")).toString() == target &&
                        b.value(QStringLiteral("sourceRef")).toString() == source) return true;
                }
                return false;
            };
            check(hasBinding(persisted, QStringLiteral("speed"), QStringLiteral("transport-save-02.belt.speed")) &&
                  hasBinding(persisted, QStringLiteral("deviation"), QStringLiteral("transport-save-02.belt.deviation")),
                  "both bindings are committed to the newly inserted canonical device");
            QMetaObject::invokeMethod(shell, "openProjectAt", Q_ARG(QVariant, QVariant(copy)));
            QMetaObject::invokeMethod(shell, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
            QTest::qWait(500);
            canvas = canvasOf(shell);
            const QVariantList reopened = controller.editingItem(conveyorId)
                .value(QStringLiteral("bindingModels")).toList();
            check(canvas && hasBinding(reopened, QStringLiteral("speed"), QStringLiteral("transport-save-02.belt.speed")) &&
                  hasBinding(reopened, QStringLiteral("deviation"), QStringLiteral("transport-save-02.belt.deviation")),
                  "saved kit bindings survive reopening the engineering file");
        } else check(false, "second kit confirmation controls available");
    }
    if (!canvas) return 1;
    // U2: insert actual non-pump assets via the canvas toolbox payload,
    // bind real engineering tags, save and reopen. The declarations are
    // available even when the asset has no default bindingModels.
    struct BindingProbe { QString assetId; QString target; QString tag; QString widgetId; QVariantList targets; };
    BindingProbe probes[] = {
        {QStringLiteral("component.industrial.tank"), QStringLiteral("level"),
         QStringLiteral("u2.tank.level"), {}, {QStringLiteral("level"), QStringLiteral("temperature"),
         QStringLiteral("capacity"), QStringLiteral("hasAlarm")}},
        {QStringLiteral("component.industrial.valve"), QStringLiteral("openPercent"),
         QStringLiteral("u2.valve.open"), {}, {QStringLiteral("openPercent"), QStringLiteral("hasAlarm")}}
    };
    const auto targetList = [&](const QVariantMap& widget) {
        QVariant out;
        return QMetaObject::invokeMethod(canvas, "bindingTargetsForWidget",
            Q_RETURN_ARG(QVariant, out), Q_ARG(QVariant, QVariant(widget))) ? out.toList() : QVariantList{};
    };
    for (auto& probe : probes) {
        QVariantMap entry;
        for (const QVariant& value : canvas->property("toolboxComponents").toList()) {
            const auto candidate = value.toMap();
            if (candidate.value(QStringLiteral("id")).toString() == probe.assetId)
                entry = candidate;
        }
        check(entry.value(QStringLiteral("catalogSource")).toString() == QStringLiteral("installed"),
              "canvas toolbox preserves installed source identity");
        QObject* library = canvas->findChild<QObject*>(QStringLiteral("canvasDockedLibrary"));
        QVariant normalized, payload;
        const bool hasPayload = library && QMetaObject::invokeMethod(library, "normalizeAssetComponent",
            Q_RETURN_ARG(QVariant, normalized), Q_ARG(QVariant, QVariant(entry))) &&
            QMetaObject::invokeMethod(library, "componentPayload", Q_RETURN_ARG(QVariant, payload),
                Q_ARG(QVariant, normalized));
        check(hasPayload && insert(canvas, payload.toMap(), 80, 100, invoked),
              "production toolbox payload inserts actual non-pump asset");
        if (!hasPayload || widgets(canvas).isEmpty()) continue;
        const auto inserted = widgets(canvas).last().toMap();
        probe.widgetId = inserted.value(QStringLiteral("id")).toString();
        check(inserted.value(QStringLiteral("assetId")).toString() == probe.assetId &&
              inserted.value(QStringLiteral("bindableProperties")).toList() == probe.targets &&
              shell->property("selectedObjectBindableProperties").toList() == probe.targets,
              "all declared targets available immediately in actual selected-object projection");
        auto wrong = inserted;
        wrong.insert(QStringLiteral("sourceVersion"), QStringLiteral("unavailable-version"));
        check(targetList(wrong).isEmpty(), "wrong locked version cannot reuse stale selectable targets");
        wrong = inserted;
        wrong.insert(QStringLiteral("assetSource"), QStringLiteral("unknown"));
        check(targetList(wrong).isEmpty(), "unknown source cannot borrow installed declarations");
        wrong = inserted;
        wrong.insert(QStringLiteral("assetSource"), QStringLiteral("project"));
        wrong.remove(QStringLiteral("bindableProperties"));
        check(targetList(wrong).isEmpty(), "project type never borrows installed declarations");
        const QVariantMap tag{{QStringLiteral("name"), probe.tag},
                              {QStringLiteral("dataType"), QStringLiteral("double")}};
        QVariant created, selected, accepted;
        check(QMetaObject::invokeMethod(shell, "addProjectTag", Q_RETURN_ARG(QVariant, created),
            Q_ARG(QVariant, QVariant(tag))) && created.toBool() &&
            QMetaObject::invokeMethod(shell, "selectWidgetById",
            Q_RETURN_ARG(QVariant, selected), Q_ARG(QVariant, QVariant(probe.widgetId))) && selected.toBool() &&
            QMetaObject::invokeMethod(shell, "bindTagToSelectedObject", Q_RETURN_ARG(QVariant, accepted),
                Q_ARG(QVariant, QVariant(probe.tag)), Q_ARG(QVariant, QVariant(probe.target)),
                Q_ARG(QVariant, QVariant(QStringLiteral("value"))), Q_ARG(QVariant, QVariant())) &&
            accepted.toBool(), "selected declared target binds a real independent engineering tag");
    }
    QVariant savedU2;
    check(QMetaObject::invokeMethod(shell, "saveActivePage", Q_RETURN_ARG(QVariant, savedU2)) &&
          savedU2.toBool(), "save actual non-pump asset bindings");
    QMetaObject::invokeMethod(shell, "openProjectAt", Q_ARG(QVariant, QVariant(copy)));
    QMetaObject::invokeMethod(shell, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
    QTest::qWait(500);
    canvas = canvasOf(shell);
    if (!canvas) return 1;
    for (const auto& probe : probes) {
        QVariant selected;
        const auto canonical = controller.editingItem(probe.widgetId);
        bool bindingFound = false;
        for (const auto& value : canonical.value(QStringLiteral("bindingModels")).toList()) {
            const auto binding = value.toMap();
            bindingFound |= binding.value(QStringLiteral("targetProperty")).toString() == probe.target &&
                            binding.value(QStringLiteral("sourceRef")).toString() == probe.tag;
        }
        check(!probe.widgetId.isEmpty() && bindingFound &&
              !canonical.contains(QStringLiteral("bindableProperties")) &&
              QMetaObject::invokeMethod(shell, "selectWidgetById", Q_RETURN_ARG(QVariant, selected),
                  Q_ARG(QVariant, QVariant(probe.widgetId))) && selected.toBool() &&
              shell->property("selectedObjectBindableProperties").toList() == probe.targets,
              "save/reopen preserves binding and derives targets without persisting a second authority");
    }
    const int beforeClosed = widgets(canvas).size();
    // A closed project must reject mutation even when a caller provides a valid asset.
    canvas->setProperty("hasProject", false);
    check(!insert(canvas, chosen, 80, 100, invoked) && invoked,
          "closed project refuses insertion");
    check(widgets(canvas).size() == beforeClosed,
          "closed-project rejection leaves canvas unchanged");
    check(canvas->property("statusIsError").toBool(),
          "closed-project rejection is visibly reported as an error");

    std::printf(failures == 0 ? "CANVAS-INSERT-CONTRACT PASS\n"
                              : "CANVAS-INSERT-CONTRACT FAIL (%d)\n", failures);
    return failures == 0 ? 0 : 1;
}
