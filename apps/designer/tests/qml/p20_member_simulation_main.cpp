// S2 P20 真实页面证据：生产 Shell 注入解析后的成员表现引用，同点位共享模拟样本键。
#include "engineering_helpers.h"

#include <QGuiApplication>
#include <QMetaObject>
#include <QPointF>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>
#include <QTemporaryDir>
#include <QVariantList>
#include <QVariantMap>
#include <QSet>
#include <QPointer>
#include <QJSValue>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUuid>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {
QQuickItem* visibleItemNamed(QQuickItem* root, const QString& name)
{
    if (!root || !root->isVisible()) return nullptr;
    if (root->objectName() == name && root->width() > 1 && root->height() > 1) return root;
    for (auto* child : root->childItems()) {
        if (auto* found = visibleItemNamed(child, name)) return found;
    }
    return nullptr;
}
QQuickItem* pumpReadout(QQuickItem* root)
{
    if (!root) return nullptr;
    const auto* mo = root->metaObject();
    if (mo->indexOfProperty("shownPressure") >= 0 && mo->indexOfProperty("shownFlow") >= 0
            && mo->indexOfProperty("statusText") >= 0) return root;
    for (auto* child : root->childItems()) {
        if (auto* found = pumpReadout(child)) return found;
    }
    return nullptr;
}
QQuickItem* firstPumpReadout(QQuickWindow* window)
{
    return pumpReadout(visibleItemNamed(window->contentItem(),
            QStringLiteral("previewWidget-page-pump-station-pump-01")));
}
QQuickItem* metricReadout(QQuickItem* root)
{
    if (!root) return nullptr;
    if (root->metaObject()->indexOfProperty("shownValue") >= 0
            && root->metaObject()->indexOfProperty("value") >= 0) return root;
    for (auto* child : root->childItems()) {
        if (auto* found = metricReadout(child)) return found;
    }
    return nullptr;
}
bool numericFact(const QVariant& v)
{
    const int type = v.metaType().id();
    return type == QMetaType::Double || type == QMetaType::Float || type == QMetaType::Int
        || type == QMetaType::UInt || type == QMetaType::LongLong || type == QMetaType::ULongLong;
}
// The shipping sample must validate. Reintroduce the two historic Bug #9
// defects only into a distinct temporary negative fixture, never the sample.
bool createHistoricConflictFixture(const QString& source, const QString& target)
{
    QFile input(source);
    if (!input.open(QIODevice::ReadOnly)) return false;
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(input.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) return false;
    QJsonObject root = doc.object();
    QJsonObject metadata = root.value("metadata").toObject();
    metadata.insert("id", QUuid::createUuid().toString(QUuid::WithoutBraces));
    root.insert("metadata", metadata);
    QJsonObject revision = root.value("revision").toObject();
    const QString sourceRevision = revision.value("revisionId").toString();
    revision.insert("revisionId", QUuid::createUuid().toString(QUuid::WithoutBraces));
    revision.insert("sequence", 1);
    revision.insert("parentRevision", QJsonValue(QJsonValue::Null));
    revision.insert("sourceRevision", sourceRevision);
    revision.insert("committedBy", QStringLiteral("test-fixture"));
    revision.insert("changeSummary", QStringLiteral("Historic Bug9 negative fixture"));
    root.insert("revision", revision);
    QJsonObject content = root.value("content").toObject();
    QJsonObject presentation = content.value("presentation").toObject();
    QJsonArray pages = presentation.value("pages").toArray();
    bool badTarget = false, doubleSource = false;
    for (qsizetype i = 0; i < pages.size(); ++i) {
        QJsonObject page = pages.at(i).toObject();
        QJsonArray items = page.value("items").toArray();
        for (qsizetype j = 0; j < items.size(); ++j) {
            QJsonObject item = items.at(j).toObject();
            if (item.value("id").toString() == QStringLiteral("metric-pressure")) {
                QJsonArray refs = item.value("memberPresentationRefs").toArray();
                if (refs.size() != 1) return false;
                QJsonObject ref = refs.at(0).toObject();
                if (ref.value("targetProperty").toString() != QStringLiteral("value")) return false;
                ref.insert("targetProperty", QStringLiteral("pressure"));
                refs.replace(0, ref); item.insert("memberPresentationRefs", refs);
                badTarget = true;
            } else if (item.value("id").toString() == QStringLiteral("pump-01")) {
                QJsonArray bindings = item.value("bindingModels").toArray();
                for (const QJsonValue& value : bindings)
                    if (value.toObject().value("targetProperty").toString() == QStringLiteral("dischargePressure")) return false;
                bindings.append(QJsonObject{{"enabled", true}, {"id", "bm.pump.pressure"},
                    {"options", QJsonObject{{"fallback", 1.28}, {"valueType", "double"}}},
                    {"sourcePath", "value"}, {"sourceRef", "pressure"}, {"sourceType", "tag"},
                    {"targetProperty", "dischargePressure"}, {"transformExpression", ""}});
                item.insert("bindingModels", bindings); doubleSource = true;
            }
            items.replace(j, item);
        }
        page.insert("items", items); pages.replace(i, page);
    }
    if (!badTarget || !doubleSource) return false;
    presentation.insert("pages", pages); content.insert("presentation", presentation); root.insert("content", content);
    QFile output(target);
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Compact);
    return output.open(QIODevice::WriteOnly | QIODevice::NewOnly) && output.write(bytes) == bytes.size();
}

QVariantList callRows(QObject* page)
{
    QVariant result;
    QMetaObject::invokeMethod(page, "bindingRows", Qt::DirectConnection,
        Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, QVariant(QString())));
    return result.toList();
}
QByteArray bytesAt(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
bool chooseCombo(QQuickWindow* window, const QString& objectName, int index)
{
    auto* combo = visibleItemNamed(window->contentItem(), objectName);
    if (!combo || !combo->property("enabled").toBool()) return false;
    const QPointF position = combo->mapToItem(window->contentItem(),
         QPointF(combo->width() / 2, combo->height() / 2));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, position.toPoint());
    QTest::qWait(70);
    QTest::keyClick(window, Qt::Key_Home);
    for (int i = 0; i < index; ++i) QTest::keyClick(window, Qt::Key_Down);
    QTest::keyClick(window, Qt::Key_Return);
    QTest::qWait(100);
    return combo->property("currentIndex").toInt() == index;
}
bool writeTwoPageFixture(const QString& source, const QString& dest, bool duplicate = false, bool reverse = false)
{
    QJsonObject root = QJsonDocument::fromJson(bytesAt(source)).object();
    QJsonObject content = root.value(QStringLiteral("content")).toObject();
    QJsonObject presentation = content.value(QStringLiteral("presentation")).toObject();
    QJsonArray pages = presentation.value(QStringLiteral("pages")).toArray();
    if (pages.size() != 1) return false;
    QJsonObject first = pages[0].toObject();
    // The historical fixture deliberately has one non-bindable draft ref
    // and one dual binding. Create an admissible working copy, preserving
    // real point identities and never relaxing production validation.
    QJsonArray firstItems = first.value(QStringLiteral("items")).toArray();
    for (int i = 0; i < firstItems.size(); ++i) {
        QJsonObject item = firstItems[i].toObject();
        const QString id = item.value(QStringLiteral("id")).toString();
        if (duplicate && id == QStringLiteral("metric-flow")) {
            // Both actual pages use the same widget identity and distinct
            // real tag sources, including the persisted simple user projection.
            item[QStringLiteral("bindings")] = QJsonArray{QJsonObject{
                {QStringLiteral("sourceRef"), QStringLiteral("flow_rate")},
                {QStringLiteral("targetProperty"), QStringLiteral("value")},
                {QStringLiteral("sourcePath"), QStringLiteral("value")}}};
            firstItems[i] = item;
        }
        if (id != QStringLiteral("metric-pressure") && id != QStringLiteral("pump-01")) continue;
        QString target = id == QStringLiteral("metric-pressure") ? QStringLiteral("value")
                                                                  : QStringLiteral("dischargePressure");
        if (id == QStringLiteral("metric-pressure")) {
            QJsonArray refs = item.value(QStringLiteral("memberPresentationRefs")).toArray();
            QJsonObject ref = refs[0].toObject();
            ref[QStringLiteral("targetProperty")] = target;
            refs[0] = ref;
            item[QStringLiteral("memberPresentationRefs")] = refs;
        }
        QJsonArray kept;
        for (const auto& model : item.value(QStringLiteral("bindingModels")).toArray())
            if (model.toObject().value(QStringLiteral("targetProperty")).toString() != target)
                kept.append(model);
        item[QStringLiteral("bindingModels")] = kept;
        firstItems[i] = item;
    }
    first[QStringLiteral("items")] = firstItems;
    pages[0] = first;
    QJsonObject second = first;
    second[QStringLiteral("id")] = QStringLiteral("page-preview-second");
    second[QStringLiteral("title")] = QStringLiteral("独立第二画面");
    second[QStringLiteral("width")] = 1280;
    second[QStringLiteral("height")] = 720;
    QJsonObject secondItem;
    for (const auto& item : first.value(QStringLiteral("items")).toArray()) {
        if (item.toObject().value(QStringLiteral("id")).toString() == QStringLiteral("metric-flow")) {
            secondItem = item.toObject();
            break;
        }
    }
    if (secondItem.isEmpty()) return false;
    secondItem[QStringLiteral("id")] = duplicate ? QStringLiteral("metric-flow") : QStringLiteral("second-flow");
    secondItem[QStringLiteral("x")] = 32;
    secondItem[QStringLiteral("y")] = 48;
    QJsonArray models = secondItem.value(QStringLiteral("bindingModels")).toArray();
    if (models.size() != 1) return false;
    QJsonObject model = models[0].toObject();
    model[QStringLiteral("id")] = QStringLiteral("bm.flow-second");
    if (duplicate) {
        model[QStringLiteral("sourceRef")] = QStringLiteral("pressure");
        secondItem[QStringLiteral("bindings")] = QJsonArray{QJsonObject{
            {QStringLiteral("sourceRef"), QStringLiteral("pressure")},
            {QStringLiteral("targetProperty"), QStringLiteral("value")},
            {QStringLiteral("sourcePath"), QStringLiteral("value")}}};
    }
    models[0] = model;
    secondItem[QStringLiteral("bindingModels")] = models;
    second[QStringLiteral("items")] = QJsonArray{secondItem};
    pages.append(second);
    presentation[QStringLiteral("pages")] = pages;
    if (duplicate && reverse)
        presentation[QStringLiteral("entryPageId")] = QStringLiteral("page-preview-second");
    content[QStringLiteral("presentation")] = presentation;
    root[QStringLiteral("content")] = content;
    QFile f(dest);
    const QByteArray bytes = QJsonDocument(root).toJson();
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
}
bool clickNamed(QQuickWindow* window, const QString& name, int wait = 120)
{
    auto* control = visibleItemNamed(window->contentItem(), name);
    if (!control || !control->isEnabled()) return false;
    const QPointF p = control->mapToItem(window->contentItem(),
        QPointF(control->width()/2, control->height()/2));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, p.toPoint());
    QTest::qWait(wait);
    return true;
}
QSet<QString> duplicateRowKeys(QObject* page)
{
    QSet<QString> result;
    for (const auto& v : callRows(page)) {
        const auto row = v.toMap();
        if (row.value("objectId").toString() == "metric-flow")
            result.insert(row.value("pageId").toString() + "|" + row.value("key").toString());
    }
    return result;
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
    const QString source = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    const QString userCopy = tmp.filePath(QStringLiteral("dual-pump-p20.hy"));
    eng::check(writeTwoPageFixture(source, userCopy), "real canonical two-page dual-pump fixture");
    const QByteArray originalFile = bytesAt(userCopy);

    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { eng::check(false, "production shell loaded"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    const QString historicConflict = tmp.filePath(QStringLiteral("dual-pump-bug9-negative.hy"));
    const bool negativeCreated = createHistoricConflictFixture(source, historicConflict);
    eng::check(negativeCreated, "Bug9 historic conflict and invalid property recreated in isolated fixture");
    if (!negativeCreated) return 1;
    eng::openAndLoad(window, historicConflict);
    eng::invokeVoid0(window, "runValidation");
    bool blockedConflict = false, blockedProperty = false;
    for (const QVariant& v : window->property("validationErrors").toList()) {
        const QVariantMap issue = v.toMap();
        const QString code = issue.value("code").toString();
        const QString id = issue.value("objectId").toString();
        const QString property = issue.value("sourceRef").toString();
        blockedConflict |= code == QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT")
            && id == QStringLiteral("pump-01") && property == QStringLiteral("dischargePressure");
        blockedProperty |= code == QStringLiteral("PRESENTATION_MEMBER_PROPERTY_NOT_BINDABLE")
            && id == QStringLiteral("metric-pressure") && property == QStringLiteral("pressure");
    }
    eng::check(window->property("validationRan").toBool() && blockedConflict && blockedProperty,
        "real P19 rejects both historic Bug9 defects by stable widget/property identity");
    const QVariantMap negativePreview = window->property("workbench").toMap().value("preview").toMap();
    eng::check(!negativePreview.value("eligible").toBool(), "invalid historic fixture cannot enter isolated simulation");
    // Open through the actual shell but never enter canvas for either page.
    eng::check(eng::invokeBool(window, "openProjectAt", QVariant(userCopy)),
        "production controller opens two real pages without loading canvas");
    QTest::qWait(200);
    const QVariantMap authoritativeBefore = controller.editingDocument();
    const int revisionBefore = controller.editingRevision();

    const QVariantMap preview = window->property("workbench").toMap()
        .value(QStringLiteral("preview")).toMap();
    // 资格还要求已执行校验；这里验证本轮修复的核心：成员引用计入绑定计数。
    eng::check(preview.value(QStringLiteral("bindingCount")).toInt() > 3,
        "member refs and canonical ordinary bindings count even on unvisited pages");

    QMetaObject::invokeMethod(window, "activatePage",
        Q_ARG(QVariant, QVariant(QStringLiteral("preview"))));
    QTest::qWait(700);
    auto* host = window->findChild<QObject*>(QStringLiteral("pageHost"));
    QObject* page = host ? host->property("item").value<QObject*>() : nullptr;
    eng::check(page != nullptr, "production P20 page is loaded");
    if (!page) return 1;
    eng::check(page->property("pageOptions").toList().size() == 2,
        "preview contains both real authoritative pages without visiting canvas");
    eng::check(page->property("selectedRevision").toString().contains(QString::number(revisionBefore))
            && page->property("selectedRevision").toString().contains(userCopy),
        "preview revision identity contains actual editing revision and project file");


    const QVariantList refs = page ? page->property("memberPresentationRefs").toList() : QVariantList();
    eng::check(refs.size() == 3, "P20 receives three resolved member refs from the Shell");
    QSet<QString> pointIds;
    bool resolved = !refs.isEmpty();
    for (const QVariant& v : refs) {
        const QString pointId = v.toMap().value(QStringLiteral("pointId")).toString();
        if (pointId.isEmpty()) resolved = false;
        pointIds.insert(pointId);
    }
    eng::check(resolved && pointIds.size() == 2,
        "every resolved ref carries pointId; two distinct points in the dual-pump fixture");

    const QVariantList rows = page ? callRows(page) : QVariantList();
    int memberRows = 0;
    QSet<QString> memberKeys;
    for (const QVariant& v : rows) {
        const QString key = v.toMap().value(QStringLiteral("key")).toString();
        if (key.startsWith(QStringLiteral("point::"))) {
            ++memberRows;
            memberKeys.insert(key);
        }
    }
    eng::check(memberRows == 3 && memberKeys.size() == 2,
        "simulation rows share one sample key per point across both widgets");

    // 生产门禁：未通过 P19 校验时启动控制不可用，不能绕过校验进入模拟。
    auto* startButton = visibleItemNamed(window->contentItem(),
        QStringLiteral("previewSimulationStartButton"));
    eng::check(startButton && startButton->isVisible()
            && !startButton->property("enabled").toBool(),
        "production simulation start is visible but gated before validation");

    // 走真实顶栏校验入口，确认 P19 校验完成、P20 修订投影进入 validated。
    auto* validateButton = visibleItemNamed(window->contentItem(),
        QStringLiteral("topbar-validate"));
    eng::check(validateButton && validateButton->isVisible(),
        "topbar validation control is visible for a real click");
    if (validateButton && validateButton->isVisible()) {
        const QPointF vp = validateButton->mapToItem(window->contentItem(),
            QPointF(validateButton->width() / 2, validateButton->height() / 2));
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, vp.toPoint());
        QTest::qWait(700);
    }
    eng::check(window->property("validationRan").toBool()
            && window->property("validationErrors").toList().isEmpty()
            && !window->property("validationStale").toBool(),
        "real validation click passed the corrected shipping sample with no blocking error");
    const QVariantList revisions = page ? page->property("revisions").toList() : QVariantList();
    bool validatedRevision = false;
    for (const QVariant& rv : revisions) {
        if (rv.toMap().value(QStringLiteral("state")).toString() == QStringLiteral("validated"))
            validatedRevision = true;
    }
    if (!validatedRevision) {
        qWarning() << "preview validation" << window->property("workbench").toMap().value(QStringLiteral("preview"))
                   << "errors" << window->property("validationErrors").value<QJSValue>().toVariant()
                   << "validationStale" << window->property("validationStale");
    }
    eng::check(validatedRevision, "P20 revision projection becomes validated after real validation");

    eng::check(chooseCombo(window, QStringLiteral("previewViewportSelector"), 2)
            && page->property("replayWidth").toInt() == 800
            && page->property("replayHeight").toInt() == 480,
        "real window selector chooses 800x480 isolated replay viewport");

    // 校验通过后用真实鼠标启动模拟；Timer 按 pointId 各写一份样本。
    startButton = visibleItemNamed(window->contentItem(),
        QStringLiteral("previewSimulationStartButton"));
    if (startButton && startButton->isVisible()) {
        const QPointF p = startButton->mapToItem(window->contentItem(),
            QPointF(startButton->width() / 2, startButton->height() / 2));
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, p.toPoint());
        QTest::qWait(1300);
    }
    const bool running = page ? page->property("running").toBool() : false;
    eng::check(running, "real start click starts the isolated simulation after validation");
    if (running) {
        const QVariantMap liveValues = page->property("liveValues").toMap();
        int livePointKeys = 0;
        for (auto it = liveValues.constBegin(); it != liveValues.constEnd(); ++it) {
            if (it.key().startsWith(QStringLiteral("point::")) && !it.value().toString().isEmpty())
                ++livePointKeys;
        }
        eng::check(livePointKeys == 2,
            "running simulation writes exactly one live sample per resolved point");
        auto* pump = firstPumpReadout(window);
        eng::check(pump && numericFact(pump->property("dischargePressure"))
                && numericFact(pump->property("flowRate"))
                && pump->property("shownPressure").toString() != QStringLiteral("—")
                && pump->property("shownFlow").toString() != QStringLiteral("—")
                && pump->property("tagFreshness").toString() == QStringLiteral("fresh"),
            "normal isolated preview renders real numeric pump samples using shared state semantics");
        auto* measurementOnly = pumpReadout(visibleItemNamed(window->contentItem(),
                QStringLiteral("previewWidget-page-pump-station-pump-02")));
        eng::check(measurementOnly && numericFact(measurementOnly->property("dischargePressure"))
                && measurementOnly->property("shownPressure").toString() != QStringLiteral("—")
                && measurementOnly->property("shownFlow").toString() == QStringLiteral("—")
                && measurementOnly->property("statusText").toString().contains(QStringLiteral("未知")),
            "measurement-only pump cannot inherit configured stopped/running or alarm facts");
        auto* pressureMetric = metricReadout(visibleItemNamed(window->contentItem(),
                QStringLiteral("previewWidget-page-pump-station-metric-pressure")));
        auto* flowMetric = metricReadout(visibleItemNamed(window->contentItem(),
                QStringLiteral("previewWidget-page-pump-station-metric-flow")));
        eng::check(pressureMetric && measurementOnly && numericFact(pressureMetric->property("value"))
                && pressureMetric->property("value").toDouble() == measurementOnly->property("dischargePressure").toDouble(),
            "shared member point supplies the exact same numeric sample to metric card and pump");
        eng::check(flowMetric && pump && numericFact(flowMetric->property("value"))
                && flowMetric->property("value").toDouble() == pump->property("flowRate").toDouble()
                && liveValues.value(QStringLiteral("tag::flow_rate")).toDouble() == pump->property("flowRate").toDouble(),
            "shared ordinary source has one typed numeric sample for metric and pump");
    }
    const QVariantMap frozen = page->property("runSnapshot").toMap();
    eng::check(frozen.value(QStringLiteral("filePath")).toString() == userCopy
            && frozen.value(QStringLiteral("revision")).toInt() == revisionBefore
            && frozen.value(QStringLiteral("pages")).toList().size() == 2
            && frozen.value(QStringLiteral("viewportPreset")).toString() == QStringLiteral("800x480"),
        "running input is a frozen real project/revision/two-page/viewport snapshot");
    auto* scenario = visibleItemNamed(window->contentItem(), QStringLiteral("previewScenarioSelector"));
    auto* viewport = visibleItemNamed(window->contentItem(), QStringLiteral("previewViewportSelector"));
    eng::check(scenario && viewport && !scenario->property("enabled").toBool()
            && !viewport->property("enabled").toBool(),
        "input and viewport controls locked while running");

    int propertiesWithValue = 0;
    for (const QVariant& v : refs) {
        const QVariantMap ref = v.toMap();
        const QString widgetId = ref.value(QStringLiteral("widgetId")).toString();
        const QString target = ref.value(QStringLiteral("targetProperty")).toString();
        if (widgetId.isEmpty() || target.isEmpty()) continue;
        QVariant result;
        QMetaObject::invokeMethod(page, "simulatedComponentProperties", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, result),
            Q_ARG(QVariant, QVariant(QVariantMap{{QStringLiteral("id"), widgetId}})));
        if (result.toMap().value(target).isValid()) ++propertiesWithValue;
    }
    eng::check(propertiesWithValue == refs.size(),
        "every member presentation ref reads a valid simulated property value");

    eng::check(chooseCombo(window, QStringLiteral("previewPageSelector"), 1)
            && page->property("activePageId").toString() == QStringLiteral("page-preview-second"),
        "real page selector switches to an unvisited second canonical page");
    const QVariantList secondItems = page->property("canvasWidgets").toList();
    eng::check(secondItems.size() == 1
            && secondItems[0].toMap().value(QStringLiteral("id")).toString() == QStringLiteral("second-flow")
            && secondItems[0].toMap().value(QStringLiteral("pageId")).toString() == QStringLiteral("page-preview-second")
            && secondItems[0].toMap().value(QStringLiteral("x")).toInt() == 32
            && visibleItemNamed(window->contentItem(), QStringLiteral("previewWidget-page-preview-second-second-flow")),
        "second-page real object identity, geometry and rendered delegate are preserved");
    eng::check(page->property("runSnapshot").toMap() == frozen
            && page->property("running").toBool(),
        "switching replay page does not change run input or restart simulation");
    const QVariantMap values = page->property("liveValues").toMap();
    eng::check(values.contains(QStringLiteral("tag::flow_rate")),
        "same canonical tag source has one shared sample across both pages");
    eng::check(controller.editingDocument() == authoritativeBefore
            && controller.editingRevision() == revisionBefore && bytesAt(userCopy) == originalFile,
        "preview leaves authoritative editing document, revision and saved bytes unchanged");

    // A true controller mutation must invalidate an existing run even while
    // the preview screen is still displayed. Never keep samples of old rN.
    eng::check(controller.renameEditingPage(QStringLiteral("page-preview-second"),
                 QStringLiteral("修改后画面"), controller.editingRevision()),
        "actual engineering edit advances revision during preview");
    QTest::qWait(100);
    eng::check(!page->property("running").toBool()
            && page->property("liveValues").toMap().isEmpty()
            && !page->property("invalidatedReason").toString().isEmpty(),
        "revision change stops preview and clears old samples with visible reason");
    eng::check(bytesAt(userCopy) == originalFile, "preview did not write modified project to disk");

    // 不同工程切换：Shell 投影必须重新解析，不残留旧工程引用。
    const QString otherSource = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/tank-level-monitoring-canonical.hy");
    const QString otherCopy = tmp.filePath(QStringLiteral("tank-other-project.hy"));
    eng::check(QFile::copy(otherSource, otherCopy), "second distinct project copy for switch");
    eng::openAndLoad(window, otherCopy);
    QTest::qWait(500);
    QMetaObject::invokeMethod(window, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("preview"))));
    QTest::qWait(250);
    QObject* otherPage = host ? host->property("item").value<QObject*>() : nullptr;
    eng::check(otherPage && !otherPage->property("running").toBool()
            && otherPage->property("liveValues").toMap().isEmpty()
            && otherPage->property("selectedRevision").toString().contains(otherCopy),
        "new engineering identity cannot retain or start old project simulation");
    eng::check(otherPage && otherPage->property("pageOptions").toList().size() == 1,
        "new project preview only exposes its actual page");

    const QVariantList refsInOther = window->property("memberPresentationRefs").toList();
    bool noDualPumpPointLeak = true;
    for (const QVariant& rv : refsInOther) {
        const QString pointId = rv.toMap().value(QStringLiteral("pointId")).toString();
        if (pointIds.contains(pointId)) noDualPumpPointLeak = false;
    }
    eng::check(noDualPumpPointLeak,
        "switching to a different project clears the previous project's member simulation points");
    eng::openAndLoad(window, userCopy);
    QTest::qWait(500);
    const QVariantList refsAfterSwitchBack = window->property("memberPresentationRefs").toList();
    eng::check(refsAfterSwitchBack.size() == 3,
        "switching back restores exactly three resolved refs, no residue");

    // Opening a fresh saved project again is a new session. Drive actual
    // validate/start controls, choose a missing-input scenario, and verify
    // there are no invented samples; the explicit stop clears input.
    QMetaObject::invokeMethod(window, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("preview"))));
    QTest::qWait(250);
    QObject* freshPage = host ? host->property("item").value<QObject*>() : nullptr;
    validateButton = visibleItemNamed(window->contentItem(), QStringLiteral("topbar-validate"));
    if (validateButton) {
        const QPointF p = validateButton->mapToItem(window->contentItem(),
             QPointF(validateButton->width() / 2, validateButton->height() / 2));
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, p.toPoint());
        QTest::qWait(600);
    }
    eng::check(freshPage && chooseCombo(window, QStringLiteral("previewScenarioSelector"), 1),
        "real input selector chooses no-observation scenario");
    startButton = visibleItemNamed(window->contentItem(), QStringLiteral("previewSimulationStartButton"));
    if (startButton) {
        const QPointF p = startButton->mapToItem(window->contentItem(),
             QPointF(startButton->width() / 2, startButton->height() / 2));
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, p.toPoint());
        QTest::qWait(900);
    }
    eng::check(freshPage && freshPage->property("running").toBool()
            && freshPage->property("effectiveScenario").toString() == QStringLiteral("missing")
            && freshPage->property("liveValues").toMap().isEmpty(),
        "no-observation simulation runs without invented samples");
    auto* missingPump = firstPumpReadout(window);
    eng::check(missingPump && missingPump->property("shownPressure").toString() == QStringLiteral("—")
            && missingPump->property("shownFlow").toString() == QStringLiteral("—")
            && missingPump->property("statusText").toString().contains(QStringLiteral("无观测数据")),
        "missing simulation hides both measurements and displays no observation");
    if (freshPage) {
        auto* stop = visibleItemNamed(window->contentItem(), QStringLiteral("previewSimulationStopButton"));
        eng::check(stop && stop->property("enabled").toBool(), "real stop control is available during replay");
        if (stop) {
            const QPointF p = stop->mapToItem(window->contentItem(),
                 QPointF(stop->width() / 2, stop->height() / 2));
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, p.toPoint());
            QTest::qWait(100);
        }
        eng::check(!freshPage->property("running").toBool() && freshPage->property("liveValues").toMap().isEmpty(),
            "stop clears run snapshot and samples");
    }
    eng::check(freshPage && chooseCombo(window, QStringLiteral("previewScenarioSelector"), 2)
            && clickNamed(window, "previewSimulationStartButton", 300)
            && freshPage->property("running").toBool(),
        "real stale sample selector and start control begin historical replay");
    const QVariantMap staleSamples = freshPage ? freshPage->property("liveValues").toMap() : QVariantMap();
    QTest::qWait(1700);
    auto* stalePump = firstPumpReadout(window);
    eng::check(!staleSamples.isEmpty() && freshPage
            && freshPage->property("liveValues").toMap() == staleSamples
            && stalePump && numericFact(stalePump->property("dischargePressure"))
            && stalePump->property("shownPressure").toString() != QStringLiteral("—")
            && stalePump->property("shownFlow").toString() != QStringLiteral("—")
            && stalePump->property("statusText").toString().contains(QStringLiteral("陈旧")),
        "stale replay retains frozen numeric history and explicitly marks stale, never live");
    eng::check(clickNamed(window, "previewSimulationStopButton", 200)
            && freshPage && freshPage->property("liveValues").toMap().isEmpty(),
        "stale replay stop clears samples");
    eng::check(bytesAt(userCopy) == originalFile, "all replay sessions preserve original file bytes");

    // Positive regression: an ordinary unique widget still supports the
    // current editor command and normal save, rather than disabling all
    // overlay handling in order to hide the duplicate-ID case.
    const QString uniqueEditCopy = tmp.filePath("unique-binding-edit.hy");
    eng::check(writeTwoPageFixture(source, uniqueEditCopy)
        && eng::invokeBool(window, "openProjectAt", QVariant(uniqueEditCopy)),
        "unique-ID project opens for ordinary binding edit");
    QTest::qWait(170);
    eng::check(eng::invokeBool(window, "activatePage", QVariant("canvas")), "unique binding canvas opened");
    QTest::qWait(170);
    eng::check(eng::invokeBool(window, "selectWidgetById", QVariant("metric-flow")), "unique real widget selected");
    QVariant uniqueResult;
    eng::check(QMetaObject::invokeMethod(window, "bindTagToSelectedObject",
            Q_RETURN_ARG(QVariant, uniqueResult), Q_ARG(QVariant, QVariant("pressure")),
            Q_ARG(QVariant, QVariant("value")), Q_ARG(QVariant, QVariant("value")),
            Q_ARG(QVariant, QVariant(1.28))) && uniqueResult.toBool()
            && window->property("projectDirty").toBool(),
        "unique widget ordinary binding command remains writable");
    eng::check(clickNamed(window, "topbar-save", 220)
            && !window->property("projectDirty").toBool(),
        "ordinary unique binding saves through real project command");
    const auto uniquePages = controller.editingDocument().value("project").toMap().value("pages").toList();
    bool savedUnique = false;
    if (!uniquePages.isEmpty()) {
        for (const auto& item : uniquePages[0].toMap().value("items").toList()) {
            if (item.toMap().value("id").toString() != "metric-flow") continue;
            for (const auto& b : item.toMap().value("bindingModels").toList())
                if (b.toMap().value("targetProperty").toString() == "value"
                        && b.toMap().value("sourceRef").toString() == "pressure")
                    savedUnique = true;
        }
    }
    eng::check(savedUnique, "unique-ID saved projection preserves requested source");

    // Real regression: the reader/validator accept a page-local duplicate
    // object identity. The historical editor prohibits ambiguous ordinary
    // binding edits, so preserve that contract and exercise both visit orders
    // and legitimate page revisions. No overlay may be hydrated by either page.
    for (bool reverse : {false, true}) {
        const QString duplicateCopy = tmp.filePath(reverse ? "duplicate-reverse.hy" : "duplicate-forward.hy");
        eng::check(writeTwoPageFixture(source, duplicateCopy, true, reverse),
            "canonical duplicate-ID fixture with two different real sources");
        const QByteArray duplicateBytes = bytesAt(duplicateCopy);
        eng::check(eng::invokeBool(window, "openProjectAt", QVariant(duplicateCopy)),
            "actual shell opens duplicate IDs without changing writer contract");
        QTest::qWait(200);
        const auto document = controller.editingDocument();
        const auto pages = document.value("project").toMap().value("pages").toList();
        if (pages.size() != 2) return 1;
        const QString firstId = pages[0].toMap().value("id").toString();
        const QString secondId = pages[1].toMap().value("id").toString();
        const QSet<QString> expected{firstId+"|tag::flow_rate", secondId+"|tag::pressure"};

        QMetaObject::invokeMethod(window, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
        QTest::qWait(350);
        QObject* canvas = host->property("item").value<QObject*>();
        const int startIndex = reverse ? 1 : 0;
        eng::check(canvas && canvas->property("currentPageIndex").toInt() == startIndex,
            "actual canvas starts from requested entry page");
        if (!canvas) return 1;
        QMetaObject::invokeMethod(canvas, "applyPageIndex", Q_ARG(QVariant, QVariant(1-startIndex)));
        QTest::qWait(150);
        eng::check(canvas->property("currentPageIndex").toInt() == 1-startIndex,
            "visit opposite real canvas page with same ID");
        const QVariant rawOverlay = window->property("objectBindings");
        const QVariantMap ob = rawOverlay.metaType() == QMetaType::fromType<QJSValue>()
            ? rawOverlay.value<QJSValue>().toVariant().toMap() : rawOverlay.toMap();
        eng::check(!ob.contains("metric-flow"), "duplicate widget never hydrates unscoped overlay");

        // An attempt to edit an ambiguous binding remains rejected, rather
        // than choosing either page by visit order. Exercise actual command.
        eng::check(eng::invokeBool(window, "selectWidgetById", QVariant("metric-flow")), "duplicate real widget selected");
        const int beforeDuplicateEdit = controller.editingRevision();
        bool editSucceeded = true;
        QVariant editResult;
        if (QMetaObject::invokeMethod(window, "bindTagToSelectedObject",
            Q_RETURN_ARG(QVariant, editResult), Q_ARG(QVariant, QVariant("pressure")),
            Q_ARG(QVariant, QVariant("value")), Q_ARG(QVariant, QVariant("value")),
            Q_ARG(QVariant, QVariant(1.0)))) editSucceeded = editResult.toBool();
        eng::check(!editSucceeded && controller.editingRevision() == beforeDuplicateEdit,
            "ambiguous binding edit rejected without choosing a page");

        // Impose actual engineering page revisions in opposite order, never
        // change the established write contract of duplicated widget IDs.
        const QString editedId = reverse ? firstId : secondId;
        eng::check(controller.renameEditingPage(editedId, "实际修订画面", controller.editingRevision()),
            "authority page revision advances after both canvas visits");
        QTest::qWait(150);
        const auto revised = controller.editingDocument();
        QMetaObject::invokeMethod(window, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("preview"))));
        QTest::qWait(250);
        QObject* duplicatePage = host->property("item").value<QObject*>();
        eng::check(duplicatePage && duplicateRowKeys(duplicatePage) == expected,
            "projected rows retain page-local binding identities after visit/edit order");
        eng::check(clickNamed(window, "topbar-validate", 400)
                && clickNamed(window, "previewSimulationStartButton", 300)
                && duplicatePage && duplicatePage->property("running").toBool(),
            "actual validated snapshot starts for legitimate same-ID pages");
        if (!duplicatePage) return 1;
        const auto duplicateSnapshot = duplicatePage->property("runSnapshot").toMap();
        const auto keys = duplicatePage->property("liveValues").toMap();
        eng::check(duplicateRowKeys(duplicatePage) == expected
                && keys.contains("tag::flow_rate") && keys.contains("tag::pressure"),
            "frozen same-ID pages reference independent existing tag keys");
        eng::check(chooseCombo(window, "previewPageSelector", reverse ? 0 : 1)
                && duplicateRowKeys(duplicatePage) == expected
                && duplicatePage->property("runSnapshot").toMap() == duplicateSnapshot,
            "switching duplicate-ID preview page preserves the frozen source mapping");
        eng::check(controller.editingDocument() == revised && bytesAt(duplicateCopy) == duplicateBytes,
            "isolated visit and replay leave saved fixture bytes and editing document unchanged");
        // Deliberately introduce an unattributable legacy overlay to verify
        // the failure path even for older in-memory dirty sessions.
        QVariantMap ambiguous = ob;
        ambiguous.insert("metric-flow", QVariantList{QVariantMap{{"sourceRef","pressure"},
            {"targetProperty","value"},{"sourcePath","value"}}});
        window->setProperty("objectBindings", ambiguous);
        QTest::qWait(100);
        eng::check(!duplicatePage->property("running").toBool()
                && duplicatePage->property("liveValues").toMap().isEmpty()
                && !duplicatePage->property("projectionBlockReason").toString().isEmpty(),
            "unattributable overlay clears active snapshot and fails closed");
        eng::check(clickNamed(window, "topbar-validate", 200)
                && !duplicatePage->property("canStart").toBool(),
            "unattributable overlay cannot be revalidated into a false preview");
        QVariant saveResult;
        eng::check(QMetaObject::invokeMethod(window, "saveActivePage", Q_RETURN_ARG(QVariant, saveResult))
                && !saveResult.toBool() && bytesAt(duplicateCopy) == duplicateBytes,
            "unattributable overlay cannot be silently discarded by saving");
        window->setProperty("objectBindings", ob);
        QTest::qWait(70);
    }

    std::printf(eng::g_failures == 0 ? "P20-MEMBER-SIM PASS\n" : "P20-MEMBER-SIM FAIL (%d)\n",
                eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
