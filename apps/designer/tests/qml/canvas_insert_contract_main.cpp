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

    // An explicit built-in Text choice must never be rotated to Button/Gauge.
    bool invoked = false;
    const QVariantMap chosen{{QStringLiteral("type"), QStringLiteral("Text")},
        {QStringLiteral("displayName"), QStringLiteral("Typed Text")}};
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
        canvas->setProperty("canvasWidgets", pinned);
        QVariant savedProjection;
        const bool serialized = QMetaObject::invokeMethod(canvas, "buildItemsFromCanvas",
            Q_RETURN_ARG(QVariant, savedProjection));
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

            QVariant mapped;
            const bool remapped = QMetaObject::invokeMethod(canvas, "mapItems",
                Q_RETURN_ARG(QVariant, mapped), Q_ARG(QVariant, QVariant(savedItems)));
            const QVariantList mappedItems = mapped.toList();
            check(remapped && !mappedItems.isEmpty()
                    && mappedItems.last().toMap().value(QStringLiteral("objectRef")).toString()
                        == QStringLiteral("obj.port.test")
                    && mappedItems.last().toMap().value(QStringLiteral("connections")).toList().size() == 1,
                  "reload maps objectRef and port-level connections back into canvas model");
        }
    }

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

    undo(canvas);
    check(widgets(canvas).size() == original, "one undo restores original canvas");

    QVariantMap malformed;
    malformed.insert(QStringLiteral("displayName"), QStringLiteral("No type"));
    check(!insert(canvas, malformed, 10, 20, invoked) && invoked,
          "missing type fails closed");
    check(widgets(canvas).size() == original, "invalid insert leaves widgets unchanged");
    check(canvas->property("statusIsError").toBool(),
          "invalid insert is visibly reported as an error");

    const QVariantMap nonexistentKit{
        {QStringLiteral("fromAssetKit"), true},
        {QStringLiteral("componentIds"), QVariantList{QStringLiteral("missing-asset-xyz")}}};
    check(!insert(canvas, nonexistentKit, 10, 20, invoked) && invoked,
          "kit with absent canonical asset rejected");
    check(widgets(canvas).size() == original, "absent asset does not create partial kit");
    check(canvas->property("statusIsError").toBool(),
          "missing industrial asset is visibly reported as an error");
    check(canvas->property("statusText").toString().contains(
              QStringLiteral("组件资产不存在")),
          "missing asset rejection is not a false missing-list rejection");

    const QVariantMap malformedKit{
        {QStringLiteral("fromAssetKit"), true},
        {QStringLiteral("componentIds"), QVariantList{QVariant(17)}}};
    check(!insert(canvas, malformedKit, 10, 20, invoked) && invoked,
          "kit rejects non-string component IDs");
    check(widgets(canvas).size() == original,
          "malformed kit cannot create an object");
    check(canvas->property("statusText").toString().contains(
              QStringLiteral("组件标识无效")),
          "malformed component ID has precise rejection reason");

    // Use the controller's actual installed asset catalog, not invented IDs.
    const QVariantList assets = controller.assetCatalog()
        .value(QStringLiteral("components")).toList();
    check(assets.size() >= 3, "canonical catalog exposes at least three assets");
    check(!assets.isEmpty()
          && !assets.constFirst().toMap().value(QStringLiteral("version")).toString().isEmpty(),
          "canonical asset projection keeps component version for pinning");
    if (assets.size() >= 3) {
        QVariantList ids;
        for (int i = 0; i < 3; ++i)
            ids.push_back(assets.at(i).toMap().value(QStringLiteral("id")));
        const QVariantMap kit{{QStringLiteral("fromAssetKit"), true},
            {QStringLiteral("componentIds"), ids}};
        check(insert(canvas, kit, 80, 120, invoked) && invoked,
              "mixed-size kit inserts from canonical assets");
        const QVariantList placed = widgets(canvas);
        check(placed.size() == original + 3, "kit creates exactly three real objects");
        if (placed.size() == original + 3) {
            const QVariantMap a = placed.at(original).toMap();
            const QVariantMap b = placed.at(original + 1).toMap();
            const QVariantMap c = placed.at(original + 2).toMap();
            const bool horizontal = b.value(QStringLiteral("x")).toInt()
                >= a.value(QStringLiteral("x")).toInt() + a.value(QStringLiteral("w")).toInt() + 24;
            const int firstRowHeight = qMax(a.value(QStringLiteral("h")).toInt(),
                b.value(QStringLiteral("h")).toInt());
            const bool vertical = c.value(QStringLiteral("y")).toInt()
                >= a.value(QStringLiteral("y")).toInt() + firstRowHeight + 24;
            check(horizontal && vertical, "kit grid avoids overlapping different-size assets");
            // Real catalog metadata must survive the kit expansion, not turn
            // into placeholder geometry or a different component identity.
            bool identityOk = true;
            bool entryPointsOk = true;
            for (int i = 0; i < 3; ++i) {
                const QVariantMap expected = assets.at(i).toMap();
                const QVariantMap actual = placed.at(original + i).toMap();
                identityOk = identityOk
                    && actual.value(QStringLiteral("assetId")).toString()
                        == expected.value(QStringLiteral("id")).toString()
                    && actual.value(QStringLiteral("componentType")).toString()
                        == expected.value(QStringLiteral("type")).toString();
                entryPointsOk = entryPointsOk
                    && actual.value(QStringLiteral("designerEntryUri")).toString()
                        == expected.value(QStringLiteral("designerEntryUri")).toString()
                    && actual.value(QStringLiteral("runtimeEntryUri")).toString()
                        == expected.value(QStringLiteral("runtimeEntryUri")).toString();
            }
            check(identityOk, "kit retains every canonical component identity");
            check(entryPointsOk, "kit retains designer/runtime asset entry points");

            // Kit is a hierarchy unit, not a flat card list: members of one
            // insertion must share a group id and record their kit origin.
            // This fails on the old addCanvasKit which called addCanvasWidget
            // with no kit context, producing disposable isolated widgets.
            const QString firstGroup = placed.at(original).toMap()
                .value(QStringLiteral("groupId")).toString();
            bool grouped = !firstGroup.isEmpty();
            for (int i = 1; i < 3 && grouped; ++i) {
                grouped = placed.at(original + i).toMap()
                    .value(QStringLiteral("groupId")).toString() == firstGroup;
            }
            check(grouped, "kit members share one stable groupId after placement");

        }

        // Canonical kit projection must carry the hierarchy semantics defined
        // by HY-ARCH-MODEL-DESIGN-001 16.4. The old DesignerKitCatalogItem
        // dropped version/tagTemplates/alarmRules/trendConfigs entirely.
        const QVariantList canonicalKits = controller.assetCatalog()
            .value(QStringLiteral("kits")).toList();
        check(!canonicalKits.isEmpty(), "canonical catalog exposes kits");
        if (!canonicalKits.isEmpty()) {
            const QVariantMap pumpKit = canonicalKits.constFirst().toMap();
            check(!pumpKit.value(QStringLiteral("version")).toString().isEmpty(),
                  "kit projection keeps version");
            check(pumpKit.contains(QStringLiteral("tagTemplates"))
                  && !pumpKit.value(QStringLiteral("tagTemplates")).toList().isEmpty(),
                  "kit projection keeps tag templates");
            check(pumpKit.contains(QStringLiteral("alarmRules"))
                  && !pumpKit.value(QStringLiteral("alarmRules")).toList().isEmpty(),
                  "kit projection keeps alarm rules");
            check(pumpKit.contains(QStringLiteral("trendConfigs"))
                  && !pumpKit.value(QStringLiteral("trendConfigs")).toList().isEmpty(),
                  "kit projection keeps trend configs");
            check(pumpKit.contains(QStringLiteral("componentVersions"))
                  && !pumpKit.value(QStringLiteral("componentVersions")).toList().isEmpty(),
                  "kit projection pins component versions");
        }
        undo(canvas);
        check(widgets(canvas).size() == original,
              "whole industrial kit reverses with one undo");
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

    // A closed project must reject mutation even when a caller provides a valid asset.
    canvas->setProperty("hasProject", false);
    check(!insert(canvas, chosen, 80, 100, invoked) && invoked,
          "closed project refuses insertion");
    check(widgets(canvas).size() == original,
          "closed-project rejection leaves canvas unchanged");
    check(canvas->property("statusIsError").toBool(),
          "closed-project rejection is visibly reported as an error");

    std::printf(failures == 0 ? "CANVAS-INSERT-CONTRACT PASS\n"
                              : "CANVAS-INSERT-CONTRACT FAIL (%d)\n", failures);
    return failures == 0 ? 0 : 1;
}
