// #120: real canonical files -> real Runtime Qt scene, without Designer,
// a broker, simulated measurements or alternative document authority.
#include "project/runtimecanonicalload.h"
#include "project/runtimeprojectview.h"
#include "core/widgets/widgetfactory.h"
#include "core/widgets/widgetmetaregistry.h"
#include "core/metadata/componentmetadata.h"
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJSValue>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QTemporaryDir>
#include <QtTest/QTest>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>

namespace {
int failures = 0;
void check(bool ok, const char* text)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", text);
    if (!ok) ++failures;
}
QByteArray bytes(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}
bool write(const QString& path, const QJsonObject& object)
{
    QFile file(path);
    const auto data = QJsonDocument(object).toJson();
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.flush();
}
QVariant asVariant(const QVariant& value)
{
    return value.metaType() == QMetaType::fromType<QJSValue>()
        ? value.value<QJSValue>().toVariant() : value;
}
QVariantMap map(const QVariant& value) { return asVariant(value).toMap(); }
QVariantList list(const QVariant& value) { return asVariant(value).toList(); }
QJsonArray pages(const QJsonObject& root)
{
    return root.value("content").toObject().value("presentation").toObject().value("pages").toArray();
}
void setPages(QJsonObject& root, const QJsonArray& value)
{
    auto content = root.value("content").toObject();
    auto presentation = content.value("presentation").toObject();
    presentation.insert("pages", value);
    content.insert("presentation", presentation);
    root.insert("content", content);
}
QJsonObject makeFixture(QJsonObject root, bool pump)
{
    auto pg = pages(root);
    auto page = pg.first().toObject();
    auto items = page.value("items").toArray();
    int source = 0;
    QString targetId = QStringLiteral("conveyor-2");
    if (pump) {
        for (int i = 0; i < items.size(); ++i) {
            auto item = items[i].toObject();
            if (item.value("id") != QStringLiteral("pump-01")) continue;
            item.insert("id", QStringLiteral("zt120-pump-02"));
            item.insert("x", 700);
            item.insert("bindingModels", QJsonArray{});
            auto properties = item.value("properties").toObject();
            properties.insert("title", QStringLiteral("2# 泵（拓扑夹具）"));
            item.insert("properties", properties);
            source = items.size();
            items.append(item);
            break;
        }
        targetId = QStringLiteral("pump-01");
    }
    auto owner = items[source].toObject();
    const QString edgeId = pump ? QStringLiteral("zt120-pump-edge") : QStringLiteral("zt120-conveyor-edge");
    QJsonObject edge{{"id", edgeId}, {"fromId", owner.value("id")}, {"toId", targetId},
        {"fromPort", QStringLiteral("out")}, {"toPort", QStringLiteral("in")},
        {"kind", QStringLiteral("process")},
        // Explicit fixture medium exercises the stored enum, not a claim
        // that the real conveying installation transports air.
        {"medium", pump ? QStringLiteral("water") : QStringLiteral("air")}};
    owner.insert("connections", QJsonArray{edge});
    items[source] = owner;
    page.insert("items", items);
    pg[0] = page;
    auto clearPage = page;
    clearPage.insert("id", QStringLiteral("zt120-clear-page"));
    clearPage.insert("title", QStringLiteral("无工艺连接画面"));
    auto independent = owner;
    independent.insert("id", QStringLiteral("zt120-independent-item"));
    independent.remove("connections");
    independent.remove("memberPresentationRefs");
    independent.remove("memberRefs");
    independent.remove("objectRef");
    independent.insert("bindingModels", QJsonArray{});
    clearPage.insert("items", QJsonArray{independent});
    pg.append(clearPage);
    setPages(root, pg);
    return root;
}
QJsonObject mutate(QJsonObject root, const QString& key, const QJsonValue& value,
                   bool duplicate = false)
{
    auto pg = pages(root);
    auto page = pg.first().toObject();
    auto items = page.value("items").toArray();
    for (int i = 0; i < items.size(); ++i) {
        auto owner = items[i].toObject();
        auto edges = owner.value("connections").toArray();
        if (edges.isEmpty()) continue;
        auto edge = edges.first().toObject();
        if (duplicate) edges.append(edge);
        else if (key == "connections") {
            owner.insert("connections", value);
            items[i] = owner;
            break;
        } else {
            edge.insert(key, value);
            edges[0] = edge;
        }
        owner.insert("connections", edges);
        items[i] = owner;
        break;
    }
    page.insert("items", items);
    pg[0] = page;
    setPages(root, pg);
    return root;
}
QVariantMap load(const QString& path)
{
#ifdef Q_OS_WIN
    auto native = std::filesystem::path(path.toStdWString());
#else
    auto native = std::filesystem::path(path.toUtf8().constData());
#endif
    const auto loaded = huayan::runtime::loadRuntimeProjectFromCanonicalPath(native);
    if (!loaded.ok()) {
        std::printf("canonical load failure: %s\n", loaded.detail.c_str());
        return {};
    }
    return huayan::runtime::runtimeProjectView(loaded.document);
}
QVariantMap topologyPage(const QVariantMap& view)
{
    return view.value("processTopology").toList().value(0).toMap();
}
bool waitCount(QObject* scene, int count)
{
    for (int i = 0; i < 50; ++i) {
        if (scene->property("processTopologyRenderedCount").toInt() == count) return true;
        QTest::qWait(40);
    }
    return false;
}
QVariantMap presentation(QObject* scene) { return map(scene->property("processTopologyPresentation")); }
QVariantMap row(QObject* scene) { return map(list(presentation(scene).value("rows")).value(0)); }
bool selectPage(QObject* scene, const QString& id)
{
    QVariant ok;
    return QMetaObject::invokeMethod(scene, "selectPage", Qt::DirectConnection,
        Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, QVariant(id))) && ok.toBool();
}
QPointF point(const QVariantMap& p)
{
    return {p.value("x").toDouble(), p.value("y").toDouble()};
}
bool samePoint(QPointF a, QPointF b) { return std::hypot(a.x()-b.x(), a.y()-b.y()) < 0.01; }
}

int main(int argc, char** argv)
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("HuayanTest"));
    QCoreApplication::setApplicationName(QStringLiteral("RuntimeProcessTopology"));
    QTemporaryDir tmp;
    check(tmp.isValid(), "isolated fixture directory");
    if (!tmp.isValid()) return 1;
    const QString samples = QStringLiteral(HUAYAN_TOPOLOGY_SAMPLES);
    const QString pumpSource = samples + QStringLiteral("/pump-station-monitoring-canonical.hy");
    const QString conveyorSource = samples + QStringLiteral("/conveyor-monitoring-canonical.hy");
    const auto pumpBytes = bytes(pumpSource), conveyorBytes = bytes(conveyorSource);
    check(!pumpBytes.isEmpty() && !conveyorBytes.isEmpty(), "two exact real canonical sample sources");
    if (pumpBytes.isEmpty() || conveyorBytes.isEmpty()) return 1;
    const auto pump = makeFixture(QJsonDocument::fromJson(pumpBytes).object(), true);
    const auto conveyor = makeFixture(QJsonDocument::fromJson(conveyorBytes).object(), false);
    const auto pumpPath = tmp.filePath(QStringLiteral("pump-topology.hy"));
    const auto conveyorPath = tmp.filePath(QStringLiteral("conveyor-topology.hy"));
    check(write(pumpPath, pump) && write(conveyorPath, conveyor), "persist independent engineering fixture copies");
    const auto pumpBefore = bytes(pumpPath), conveyorBefore = bytes(conveyorPath);
    const auto pumpView = load(pumpPath), conveyorView = load(conveyorPath);
    const auto pumpTopology = topologyPage(pumpView), conveyorTopology = topologyPage(conveyorView);
    check(pumpView.value("viewAuthority").toString() ==
          QString::fromUtf8(huayan::runtime::runtimeProjectViewAuthorityToken()),
          "real canonical ProjectDocument remains view authority");
    check(pumpTopology.value("edges").toList().size() == 1
          && conveyorTopology.value("edges").toList().size() == 1
          && pumpTopology.value("diagnostics").toList().isEmpty()
          && conveyorTopology.value("diagnostics").toList().isEmpty(),
          "strict page topology retains one declared edge per real source fixture");
    const auto pumpEdge = pumpTopology.value("edges").toList().value(0).toMap();
    check(pumpEdge.value("fromId") == QStringLiteral("zt120-pump-02")
        && pumpEdge.value("toId") == QStringLiteral("pump-01")
        && pumpEdge.value("fromPort") == QStringLiteral("out")
        && pumpEdge.value("toPort") == QStringLiteral("in")
        && pumpEdge.value("medium") == QStringLiteral("water")
        && pumpEdge.value("kind") == QStringLiteral("process"),
        "exact edge semantics, no field fallback");
    check(QJsonValue::fromVariant(pumpView.value("pages")).toArray() == pages(pump)
        && QJsonValue::fromVariant(conveyorView.value("pages")).toArray() == pages(conveyor),
        "opaque presentation pages remain equivalent; topology is derived only");

    struct Bad { const char* key; QJsonValue value; bool duplicate; const char* expected; };
    const Bad cases[] = {
        {"fromId", QStringLiteral("pump-01"), false, "CONNECTION_ENDPOINT_INVALID"},
        {"toId", QStringLiteral("zt120-independent-item"), false, "CONNECTION_ENDPOINT_INVALID"},
        {"toId", QStringLiteral("zt120-pump-02"), false, "CONNECTION_ENDPOINT_INVALID"},
        {"toId", QStringLiteral("not-a-widget"), false, "CONNECTION_ENDPOINT_INVALID"},
        {"id", QString(), false, "CONNECTION_ID_INVALID"},
        {"id", {}, true, "CONNECTION_ID_DUPLICATE"},
        {"fromPort", QStringLiteral("not-a-port"), false, "CONNECTION_PORT_UNSUPPORTED"},
        {"toPort", QJsonValue(), false, "CONNECTION_PORT_UNSUPPORTED"},
        {"medium", QStringLiteral("unknown"), false, "CONNECTION_MEDIUM_UNSUPPORTED"},
        {"kind", QStringLiteral("execution"), false, "CONNECTION_KIND_UNSUPPORTED"},
        {"connections", QJsonObject{}, false, "CONNECTIONS_NOT_ARRAY"}
    };
    QVariantMap rejected;
    int badIndex = 0;
    for (const auto& bad : cases) {
        const auto path = tmp.filePath(QStringLiteral("bad-%1.hy").arg(++badIndex));
        const auto object = mutate(pump, QString::fromUtf8(bad.key), bad.value, bad.duplicate);
        check(write(path, object), "persist negative canonical copy");
        const auto view = load(path);
        const auto p = topologyPage(view);
        const auto diagnostics = p.value("diagnostics").toList();
        const bool ok = !view.isEmpty() && p.value("edges").toList().isEmpty()
            && !diagnostics.isEmpty() && diagnostics.first().toMap().value("code") == QString::fromUtf8(bad.expected);
        check(ok, bad.expected);
        if (badIndex == 2) rejected = view;
    }
    auto hidden = pump;
    auto hiddenPages = pages(hidden);
    auto hiddenPage = hiddenPages.first().toObject();
    auto hiddenItems = hiddenPage.value("items").toArray();
    for (int i = 0; i < hiddenItems.size(); ++i) {
        auto item = hiddenItems[i].toObject();
        if (item.value("id") != QStringLiteral("pump-01")) continue;
        item.insert("visible", false);
        hiddenItems[i] = item;
    }
    hiddenPage.insert("items", hiddenItems);
    hiddenPages[0] = hiddenPage;
    setPages(hidden, hiddenPages);
    auto hiddenPath = tmp.filePath(QStringLiteral("hidden-endpoint.hy"));
    check(write(hiddenPath, hidden), "persist fixture with actual hidden endpoint");
    const auto hiddenView = load(hiddenPath);
    check(topologyPage(hiddenView).value("edges").toList().size() == 1,
        "canonical stored edge exists; visual eligibility remains separate");
    if (pumpView.isEmpty() || conveyorView.isEmpty() || rejected.isEmpty()) return 1;

    ComponentMetadataRegistry::loadBuiltinAssetCatalog();
    WidgetMetaRegistry::loadBuiltinAssetCatalog();
    WidgetFactory factory;
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));
    engine.rootContext()->setContextProperty(QStringLiteral("widgetFactory"), &factory);
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/apps/runtime/qml/app/HyRuntimeScene.qml")));
    QQuickWindow window;
    window.resize(1366, 768);
    std::unique_ptr<QObject> owned(component.createWithInitialProperties({
        {QStringLiteral("width"), 1366}, {QStringLiteral("height"), 768},
        {QStringLiteral("projectDocument"), pumpView}}));
    auto* scene = qobject_cast<QQuickItem*>(owned.get());
    if (!scene) {
        for (const auto& error : component.errors())
            std::printf("QML: %s\n", qPrintable(error.toString()));
        check(false, "actual production Runtime scene constructed");
        return 1;
    }
    scene->setParentItem(window.contentItem());
    window.show();
    check(waitCount(scene, 1), "real Runtime Canvas actually painted one pump edge");
    auto* layer = scene->findChild<QQuickItem*>(QStringLiteral("runtimeProcessTopologyCanvas"));
    auto* from = scene->findChild<QQuickItem*>(QStringLiteral("zt120-pump-02"));
    auto* to = scene->findChild<QQuickItem*>(QStringLiteral("pump-01"));
    check(layer && from && to && layer->parentItem() == from->parentItem()
          && layer->parentItem() == to->parentItem(), "edge layer and real equipment share the same stage");
    if (!(layer && from && to)) return 1;
    const auto stageTopLeft = layer->mapToScene({0, 0});
    const auto stageBottomRight = layer->mapToScene({layer->width(), layer->height()});
    check(stageTopLeft.x() >= 200.0 - 0.01 && stageTopLeft.y() >= -0.01
        && stageBottomRight.x() <= scene->width() + 0.01
        && stageBottomRight.y() <= scene->height() + 0.01,
        "initial fit uses actual content viewport rather than including sidebar");
    const auto edge = row(scene);
    const auto p1 = point(map(edge.value("p1"))), p2 = point(map(edge.value("p2")));
    check(samePoint(layer->mapToScene(p1), from->mapToScene({from->width(), from->height()/2}))
          && samePoint(layer->mapToScene(p2), to->mapToScene({0, to->height()/2})),
          "actual visual card-edge endpoint positions correspond to source and destination");
    const auto before = layer->mapToScene(p1);
    check(QMetaObject::invokeMethod(scene, "zoomIn", Qt::DirectConnection)
        && QMetaObject::invokeMethod(scene, "panBy", Qt::DirectConnection,
            Q_ARG(QVariant, QVariant(30)), Q_ARG(QVariant, QVariant(-15))),
        "real Runtime zoom and pan actions");
    QTest::qWait(80);
    check(!samePoint(before, layer->mapToScene(p1))
        && samePoint(layer->mapToScene(p1), from->mapToScene({from->width(), from->height()/2}))
        && samePoint(layer->mapToScene(p2), to->mapToScene({0, to->height()/2})),
        "zoom/pan preserve identical actual endpoint transform");
    check(selectPage(scene, QStringLiteral("zt120-clear-page")) && waitCount(scene, 0)
        && scene->property("processTopologyDeclaredCount").toInt() == 0,
        "page switch clears all previously rendered edges");
    check(selectPage(scene, QStringLiteral("page-pump-station")) && waitCount(scene, 1),
        "return to source page recreates exactly the saved edge");
    scene->setProperty("projectDocument", conveyorView);
    // A previous frame may have the same count. Wait for the NEW scene
    // identity and its independently completed paint, not the count alone.
    for (int i = 0; i < 50; ++i) {
        if (scene->property("currentPageId").toString() == QStringLiteral("page-conveyor")
                && row(scene).value("fromId") == QStringLiteral("conveyor-1")
                && scene->property("processTopologyRenderedCount").toInt() == 1) break;
        QTest::qWait(40);
    }
    std::printf("SWITCH page=%s from=%s to=%s painted=%d errors=%d\n",
        qPrintable(scene->property("currentPageId").toString()),
        qPrintable(row(scene).value("fromId").toString()),
        qPrintable(row(scene).value("toId").toString()),
        scene->property("processTopologyRenderedCount").toInt(),
        scene->property("processTopologyErrorCount").toInt());
    check(waitCount(scene, 1) && row(scene).value("fromId") == QStringLiteral("conveyor-1")
        && row(scene).value("toId") == QStringLiteral("conveyor-2")
        && scene->property("currentPageId").toString() == QStringLiteral("page-conveyor"),
        "switch to other real engineering source: no prior pump identity survives");
    scene->setProperty("projectDocument", hiddenView);
    QTest::qWait(120);
    const auto hiddenErrors = list(presentation(scene).value("diagnostics"));
    check(waitCount(scene, 0) && map(hiddenErrors.value(0)).value("code") ==
            QStringLiteral("CONNECTION_VISUAL_ENDPOINT_UNAVAILABLE"),
        "real hidden visual endpoint rejects the stored edge, no fake line");
    scene->setProperty("projectDocument", rejected);
    QTest::qWait(120);
    check(waitCount(scene, 0) && scene->property("processTopologyErrorCount").toInt() > 0,
        "real Runtime invalid page rejects whole topology, no fake visual line");
    const auto* notice = scene->findChild<QObject*>(QStringLiteral("runtimeProcessTopologyNoticeText"));
    check(notice && notice->property("text").toString().contains(QStringLiteral("工艺拓扑未呈现")),
        "persistent Runtime human-readable rejection notice");
    check(bytes(pumpSource) == pumpBytes && bytes(conveyorSource) == conveyorBytes
          && bytes(pumpPath) == pumpBefore && bytes(conveyorPath) == conveyorBefore,
          "source and loaded persisted fixture bytes unchanged, zero writes");
    std::printf("RUNTIME-PROCESS-TOPOLOGY %s (%d failures)\n", failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
