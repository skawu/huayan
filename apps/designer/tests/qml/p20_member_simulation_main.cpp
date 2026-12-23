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
bool writeTwoPageFixture(const QString& source, const QString& dest)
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
    secondItem[QStringLiteral("id")] = QStringLiteral("second-flow");
    secondItem[QStringLiteral("x")] = 32;
    secondItem[QStringLiteral("y")] = 48;
    QJsonArray models = secondItem.value(QStringLiteral("bindingModels")).toArray();
    if (models.size() != 1) return false;
    QJsonObject model = models[0].toObject();
    model[QStringLiteral("id")] = QStringLiteral("bm.flow-second");
    models[0] = model;
    secondItem[QStringLiteral("bindingModels")] = models;
    second[QStringLiteral("items")] = QJsonArray{secondItem};
    pages.append(second);
    presentation[QStringLiteral("pages")] = pages;
    content[QStringLiteral("presentation")] = presentation;
    root[QStringLiteral("content")] = content;
    QFile f(dest);
    const QByteArray bytes = QJsonDocument(root).toJson();
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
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
    eng::check(window->property("validationRan").toBool(),
        "real validation click ran the P19 check");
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
    eng::check(bytesAt(userCopy) == originalFile, "all replay sessions preserve original file bytes");

    std::printf(eng::g_failures == 0 ? "P20-MEMBER-SIM PASS\n" : "P20-MEMBER-SIM FAIL (%d)\n",
                eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
