// new_project_main.cpp — #1177 P0-B 任务二：新建工程真实可编辑性
//
// 用真实 ProjectDocumentController + Shell/Canvas 验证：
//   1. 首次启动进入 P01，无自动创建行为（currentProject 为空，无 .hy 创建）。
//   2. 用户明确新建 → 得到正式工程身份，建立可编辑画布上下文（projectReady）。
//   3. 首次保存契约：新建后 projectFilePath() 对应的 .hy 尚不存在，保存后才建立。
//   4. 添加组件 → 保存 → 退出（当前进程关闭意象由重开模拟）→ 重开能够恢复。
//   5. 创建失败（返回空身份）时不进入虚假的工程就绪状态（代码守卫，CODE VERIFIED）。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QMetaObject>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QString>
#include <QTest>
#include <QVariant>
#include <QVariantMap>
#include <QVariantList>
#include <QFile>
#include <QDir>
#include <QTemporaryDir>
#include <QUuid>
#include <cstdio>

#include "engineering_helpers.h"

namespace {
bool callCreate(QObject* w, const QString& name)
{
    return QMetaObject::invokeMethod(w, "createAndOpenNewProject", Qt::DirectConnection,
        Q_ARG(QVariant, QVariant(name)));
}
bool callAddWidget(QObject* canvas, const QString& label)
{
    QVariantMap info;
    info[QStringLiteral("panelClassHint")] = QStringLiteral("IndustrialMetricCard");
    return QMetaObject::invokeMethod(canvas, "addCanvasWidget", Qt::DirectConnection,
        Q_ARG(QVariant, QVariant(label)),
        Q_ARG(QVariant, QVariant(200.0)),
        Q_ARG(QVariant, QVariant(160.0)),
        Q_ARG(QVariant, QVariant(QStringLiteral("new-widget-1"))),
        Q_ARG(QVariant, QVariant(info)));
}
} // namespace

int main(int argc, char* argv[])
{
    // C. 隔离新建工程测试：先捕获真实环境仓库位置（事后核对无污染），再用 QTemporaryDir 约束
    // 本测试使用的工程仓库与文件位置，禁止写入开发人员正式 AppData 工程库。
    const QByteArray origUser = qgetenv("USERPROFILE");
    const QByteArray origAppData = qgetenv("APPDATA");
    const QString realEngRepo = QDir::homePath() + QStringLiteral("/.huayan/engineering-projects");
    const QString realDesignerDir = QString::fromLocal8Bit(origAppData) + QStringLiteral("/huayan/designer");
    auto listDir = [](const QString& d) {
        QDir dir(d);
        QStringList e = dir.entryList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot);
        e.sort();
        return e;
    };
    const QStringList beforeEng = listDir(realEngRepo);
    const QStringList beforeDes = listDir(realDesignerDir);

    // 重定向工程仓库/可写位置到临时目录：engineeringProjectsDir 用 HomeLocation(USERPROFILE)，
    // projectFilePath 用 AppDataLocation(APPDATA)，二者均指向临时根，确保零真实仓库写入。
    QTemporaryDir tmp;
    const QByteArray tmpRoot = tmp.path().toLocal8Bit();
    qputenv("APPDATA", tmpRoot);
    qputenv("LOCALAPPDATA", tmpRoot);
    qputenv("USERPROFILE", tmpRoot);
    qputenv("HUAYAN_HOME_DIR", tmpRoot);

    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    ProjectDocumentController controller;
    QObject::connect(&app, &QGuiApplication::aboutToQuit, &controller, &QObject::deleteLater);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { std::printf("FAIL: shell did not load\n"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920);
    window->setHeight(1080);
    window->show();
    QTest::qWait(300);

    // ── 1. 首次启动：进入 P01，无自动创建 ──
    {
        const QVariantMap p = window->property("currentProject").toMap();
        const bool empty = p.isEmpty() || p.value(QStringLiteral("projectId")).toString().isEmpty();
        eng::check(empty, QStringLiteral("first launch: no auto-create, currentProject empty=%1").arg(empty).toLocal8Bit().constData());
    }

    // ── 2. 用户明确新建 → 正式身份 + 可编辑上下文（文件位置受 QTemporaryDir 约束）──
    callCreate(window, QStringLiteral("P0B-新建工程"));
    QTest::qWait(300);
    eng::activateP11(window);
    QString newId;
    QString newPath;
    {
        const QVariantMap p = window->property("currentProject").toMap();
        newId = p.value(QStringLiteral("projectId")).toString();
        const bool ready = window->property("projectReady").toBool();
        // 新建后 canonical 文件尚不存在（首次保存契约）。
        newPath = controller.projectFilePath(newId);
        const bool existsBeforeSave = QFile::exists(newPath);
        const bool underTemp = newPath.startsWith(tmp.path());
        eng::check(!newId.isEmpty() && ready && !existsBeforeSave && underTemp,
            QStringLiteral("create: id=%1 ready=%2 fileExistsBeforeSave=%3 underTemp=%4")
                .arg(newId).arg(ready).arg(existsBeforeSave).arg(underTemp).toLocal8Bit().constData());
    }

    // A different missing path that merely contains the current project ID
    // must not masquerade as a successfully opened engineering file.
    // The exact first-save path may still read the unsaved editing session.
    {
        const QString unrelated = QDir(tmp.path()).filePath(
            QStringLiteral("missing-") + newId + QStringLiteral(".hy"));
        const QVariantMap refused = controller.loadProject(unrelated);
        const QVariantMap initial = controller.loadProject(newPath);
        const QString initialId = initial.value(QStringLiteral("project"))
                                      .toMap().value(QStringLiteral("projectId")).toString();
        eng::check(refused.isEmpty() && initialId == newId,
            QStringLiteral("first-save load boundary: wrongPathRejected=%1 exactPathHasIdentity=%2")
                .arg(refused.isEmpty()).arg(initialId == newId).toLocal8Bit().constData());
    }

    // ── 4. 添加组件 → 保存 → 重开恢复 ──
    {
        QObject* p11 = eng::canvasItem(window);
        const bool added = callAddWidget(p11, QStringLiteral("新建指标卡"));
        QTest::qWait(100);
        const int afterAdd = eng::canvasWidgets(window).size();
        const bool dirtyAfterAdd = window->property("projectDirty").toBool();

        // An ordinary workspace round-trip must not reload the prior disk
        // snapshot, discard the new widget, or claim that it was saved.
        const bool openedDataWorkspace = eng::invokeBool(
            window, "activatePage", QVariant(QStringLiteral("P14")));
        QTest::qWait(80);
        eng::activateP11(window);
        QTest::qWait(120);
        const int afterRoundTrip = eng::canvasWidgets(window).size();
        const bool dirtyAfterRoundTrip = window->property("projectDirty").toBool();
        const QVariantMap editing = controller.editingDocument();
        const QVariantList editingPages = editing.value(QStringLiteral("project"))
                                             .toMap().value(QStringLiteral("pages")).toList();
        const int authoritativeItems = editingPages.isEmpty() ? -1
            : editingPages.constFirst().toMap().value(QStringLiteral("items")).toList().size();
        eng::check(openedDataWorkspace && afterRoundTrip == 1
                       && dirtyAfterRoundTrip && authoritativeItems == 1,
            QStringLiteral("workspace return: nav=%1 canvas=%2 dirty=%3 authority=%4")
                .arg(openedDataWorkspace).arg(afterRoundTrip)
                .arg(dirtyAfterRoundTrip).arg(authoritativeItems).toLocal8Bit().constData());

        // A stale/foreign page ID must never fall back to the sole page.
        const int beforeWrongPageRevision = controller.editingRevision();
        const QVariantList beforeWrongPageItems = editingPages.constFirst().toMap()
            .value(QStringLiteral("items")).toList();
        const bool wrongPageRejected = !controller.syncEditingPageItems(
            QStringLiteral("page-not-in-this-project"), beforeWrongPageItems,
            beforeWrongPageRevision);
        const QVariantList afterWrongPagePages = controller.editingDocument()
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("pages")).toList();
        const bool wrongPageUnchanged = controller.editingRevision() == beforeWrongPageRevision
            && !afterWrongPagePages.isEmpty()
            && afterWrongPagePages.constFirst().toMap()
                   .value(QStringLiteral("items")).toList() == beforeWrongPageItems;
        eng::check(wrongPageRejected && wrongPageUnchanged,
            "stale page identity rejected without altering the only page");

        eng::invokeVoid0(window, "saveActivePage");
        QTest::qWait(200);
        const bool existsAfterSave = QFile::exists(newPath);
        eng::check(added && afterAdd == 1 && dirtyAfterAdd && existsAfterSave,
            QStringLiteral("add+save: added=%1 widgets=%2 dirtyAfterAdd=%3 fileExistsAfterSave=%4")
                .arg(added).arg(afterAdd).arg(dirtyAfterAdd).arg(existsAfterSave).toLocal8Bit().constData());
    }

    // P10 must manage the same editable project and persist a newly created
    // page to the real .hy, rather than showing local demo-only pages.
    {
        const bool p10Opened = eng::invokeBool(
            window, "activatePage", QVariant(QStringLiteral("P10")));
        QTest::qWait(120);
        QObject* p10 = eng::canvasItem(window);
        const bool created = eng::invokeVoid0(p10, "addPage");
        QTest::qWait(120);
        const QVariantList sessionPages = controller.editingDocument()
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("pages")).toList();
        const QVariantList diskPages = controller.loadProject(newPath)
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("pages")).toList();
        eng::check(p10Opened && created && sessionPages.size() == 2
                       && diskPages.size() == 2 && !window->property("projectDirty").toBool(),
            QStringLiteral("P10 real add/save: opened=%1 invoked=%2 session=%3 disk=%4")
                .arg(p10Opened).arg(created)
                .arg(sessionPages.size()).arg(diskPages.size()).toLocal8Bit().constData());
    }

    // P09 must count all engineering pages, not only the last visited
    // canvas. Navigate to the empty second page, then locate the instance
    // stored on the first page through P09's user-facing entry.
    {
        const QVariantList pages = controller.editingDocument()
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("pages")).toList();
        const QString firstPageId = pages.size() >= 2
            ? pages.constFirst().toMap().value(QStringLiteral("id")).toString() : QString();
        const QString secondPageId = pages.size() >= 2
            ? pages.at(1).toMap().value(QStringLiteral("id")).toString() : QString();
        const bool secondRequested = !secondPageId.isEmpty()
            && eng::invokeVoidArgs(window, "openCanvasScreen", QVariantList{secondPageId});
        QTest::qWait(150);
        const bool secondEmpty = eng::canvasWidgets(window).isEmpty();
        const bool p09Opened = eng::invokeBool(
            window, "activatePage", QVariant(QStringLiteral("P09")));
        QTest::qWait(120);
        QObject* p09 = eng::canvasItem(window);
        const QVariantList instances = p09
            ? p09->property("instances").toList() : QVariantList();
        const QVariantMap first = instances.isEmpty()
            ? QVariantMap{} : instances.constFirst().toMap();
        const bool sourcePageCorrect = first.value(QStringLiteral("_pageId")).toString()
            == firstPageId;
        const bool located = p09 && !instances.isEmpty()
            && eng::invokeVoidArgs(p09, "goToWidget", QVariantList{first});
        QTest::qWait(180);
        QObject* canvas = eng::canvasItem(window);
        const bool backToFirst = canvas && canvas->property("currentPageIndex").toInt() == 0
            && eng::canvasWidgets(window).size() == 1;
        eng::check(secondRequested && secondEmpty && p09Opened
                       && instances.size() == 1 && sourcePageCorrect
                       && located && backToFirst,
            QStringLiteral("P09 cross-page where-used: second=%1 empty=%2 opened=%3 instances=%4 source=%5 locate=%6 returned=%7")
                .arg(secondRequested).arg(secondEmpty).arg(p09Opened)
                .arg(instances.size()).arg(sourcePageCorrect)
                .arg(located).arg(backToFirst).toLocal8Bit().constData());
    }

    // P13 user operation: create and edit a real source definition, reject
    // invalid ports, save to canonical dataSources, then delete and save.
    // No broker connection or credential is fabricated by this flow.
    {
        const bool opened = eng::invokeBool(
            window, "activatePage", QVariant(QStringLiteral("P13")));
        QTest::qWait(120);
        QObject* p13 = eng::canvasItem(window);
        QVariant createdId;
        const bool invoked = p13 && QMetaObject::invokeMethod(
            p13, "addSource", Qt::DirectConnection, Q_RETURN_ARG(QVariant, createdId));
        const QString id = createdId.toString();
        const bool renamed = !id.isEmpty() && eng::invokeBoolArgs(
            p13, "updateField", QVariantList{id, QStringLiteral("label"),
                QStringLiteral("主泵 MQTT")});
        const bool hostSet = !id.isEmpty() && eng::invokeBoolArgs(
            p13, "updateField", QVariantList{id, QStringLiteral("config.host"),
                QStringLiteral("broker.example")});
        const int revisionBeforeInvalid = controller.editingRevision();
        const bool invalidRejected = !id.isEmpty() && !eng::invokeBoolArgs(
            p13, "updateField", QVariantList{id, QStringLiteral("config.port"),
                QStringLiteral("70000")});
        const bool invalidKeptRevision = controller.editingRevision() == revisionBeforeInvalid;
        const bool enabled = !id.isEmpty() && eng::invokeBoolArgs(
            p13, "updateField", QVariantList{id, QStringLiteral("enabled"), true});
        const QVariantList sessionSources = controller.editingDocument()
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("dataSources")).toList();
        const QVariantMap definition = sessionSources.isEmpty()
            ? QVariantMap{} : sessionSources.constFirst().toMap();
        const QVariantMap config = definition.value(QStringLiteral("config")).toMap();
        const bool draftCorrect = sessionSources.size() == 1
            && definition.value(QStringLiteral("id")).toString() == id
            && definition.value(QStringLiteral("label")).toString() == QStringLiteral("主泵 MQTT")
            && config.value(QStringLiteral("host")).toString() == QStringLiteral("broker.example")
            && config.value(QStringLiteral("port")).toInt() == 1883
            && definition.value(QStringLiteral("enabled")).toBool()
            && !definition.contains(QStringLiteral("credential"));
        const bool dirty = window->property("projectDirty").toBool();
        const bool saved = eng::invokeBoolArgs(window, "saveActivePage", {});
        const QVariantList diskSources = controller.loadProject(newPath)
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("dataSources")).toList();
        const bool diskCorrect = diskSources.size() == 1
            && diskSources.constFirst().toMap() == definition;
        eng::check(opened && invoked && renamed && hostSet && invalidRejected
                       && invalidKeptRevision && enabled && draftCorrect
                       && dirty && saved && diskCorrect,
            QStringLiteral("P13 source CRUD/save: opened=%1 create=%2 rename=%3 host=%4 invalid=%5 revSafe=%6 enabled=%7 draft=%8 dirty=%9 saved=%10 disk=%11")
                .arg(opened).arg(invoked).arg(renamed).arg(hostSet)
                .arg(invalidRejected).arg(invalidKeptRevision).arg(enabled)
                .arg(draftCorrect).arg(dirty).arg(saved).arg(diskCorrect)
                .toLocal8Bit().constData());

        const bool removed = !id.isEmpty() && eng::invokeBoolArgs(
            p13, "removeSource", QVariantList{id});
        const bool deleteSaved = eng::invokeBoolArgs(window, "saveActivePage", {});
        const QVariantList afterDelete = controller.loadProject(newPath)
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("dataSources")).toList();
        eng::check(removed && deleteSaved && afterDelete.isEmpty(),
                   "P13 delete persists as an empty canonical dataSources list");
    }

    // P14 user flow: create a typed point definition in the live project,
    // reject duplicate names, preserve "no sample value" in canonical storage.
    {
        const bool opened = eng::invokeBool(
            window, "activatePage", QVariant(QStringLiteral("P14")));
        QTest::qWait(100);
        QObject* p14 = eng::canvasItem(window);
        const QVariantMap definition{
            {QStringLiteral("name"), QStringLiteral("pump.pressure")},
            {QStringLiteral("dataType"), QStringLiteral("double")},
            {QStringLiteral("unit"), QStringLiteral("MPa")},
            {QStringLiteral("description"), QStringLiteral("出口压力")}};
        const bool created = eng::invokeBoolArgs(
            p14, "submitPoint", QVariantList{definition});
        const bool duplicateRejected = !eng::invokeBoolArgs(
            p14, "submitPoint", QVariantList{definition});
        const bool dirty = window->property("projectDirty").toBool();
        const bool saved = eng::invokeBoolArgs(window, "saveActivePage", {});
        const QVariantList diskTags = controller.loadProject(newPath)
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("tags")).toList();
        const QVariantMap stored = diskTags.isEmpty() ? QVariantMap{}
            : diskTags.constFirst().toMap();
        const bool correct = diskTags.size() == 1
            && stored.value(QStringLiteral("name")).toString()
                == QStringLiteral("pump.pressure")
            && stored.value(QStringLiteral("dataType")).toString()
                == QStringLiteral("double")
            && !stored.contains(QStringLiteral("value"));
        eng::check(opened && created && duplicateRejected && dirty && saved && correct,
            QStringLiteral("P14 point definition: opened=%1 created=%2 duplicate=%3 dirty=%4 saved=%5 canonical=%6")
                .arg(opened).arg(created).arg(duplicateRejected).arg(dirty)
                .arg(saved).arg(correct).toLocal8Bit().constData());

        // Regression: create a SECOND point in P14, return to P11 and save
        // from the canvas toolbar path. That save must not silently drop the
        // unsaved P14 definition or falsely clear the dirty marker.
        const QVariantMap secondDefinition{
            {QStringLiteral("name"), QStringLiteral("pump.flow")},
            {QStringLiteral("dataType"), QStringLiteral("double")},
            {QStringLiteral("unit"), QStringLiteral("m3/h")}};
        const bool secondCreated = eng::invokeBoolArgs(
            p14, "submitPoint", QVariantList{secondDefinition});
        const bool dirtyBeforeCanvasSave = window->property("projectDirty").toBool();
        eng::activateP11(window);
        const bool canvasSaved = eng::invokeBoolArgs(window, "saveActivePage", {});
        const QVariantList bothTags = controller.loadProject(newPath)
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("tags")).toList();
        bool secondPersisted = false;
        for (const QVariant &tag : bothTags) {
            if (tag.toMap().value(QStringLiteral("name")).toString()
                    == QStringLiteral("pump.flow")) secondPersisted = true;
        }
        eng::check(secondCreated && dirtyBeforeCanvasSave && canvasSaved
                       && bothTags.size() == 2 && secondPersisted
                       && !window->property("projectDirty").toBool(),
            "P14 point survives P14-to-P11 canvas Save and canonical reopen");

        // A missing source must block validation despite process-global
        // TagManager or sample catalog state.
        QVariantMap doc = controller.editingDocument();
        QVariantMap project = doc.value(QStringLiteral("project")).toMap();
        QVariantList pages = project.value(QStringLiteral("pages")).toList();
        if (!pages.isEmpty()) {
            QVariantMap page = pages.first().toMap();
            QVariantList items = page.value(QStringLiteral("items")).toList();
            if (!items.isEmpty()) {
                QVariantMap item = items.first().toMap();
                item.insert(QStringLiteral("bindingModels"), QVariantList{
                    QVariantMap{
                        {QStringLiteral("sourceRef"), QStringLiteral("point.does.not.exist")},
                        {QStringLiteral("targetProperty"), QStringLiteral("value")}}});
                items[0] = item;
                page.insert(QStringLiteral("items"), items);
                pages[0] = page;
                project.insert(QStringLiteral("pages"), pages);
            }
        }
        const QVariantMap result = controller.validateDesignerDocument(
            QVariantMap{{QStringLiteral("project"), project}});
        bool rejectedMissing = false;
        for (const QVariant &issue : result.value(QStringLiteral("errors")).toList()) {
            if (issue.toMap().value(QStringLiteral("code")).toString()
                    == QStringLiteral("BINDING_SOURCE_NOT_FOUND")) {
                rejectedMissing = true;
                break;
            }
        }
        eng::check(rejectedMissing, "P19 validation rejects a binding to an absent engineering tag");
    }

    // 重开（模拟完全退出后新进程打开同一工程）：经真实 Controller + 画布 loadCanvasLayout。
    eng::openAndLoad(window, newPath);
    {
        const QVariantMap p = window->property("currentProject").toMap();
        const QString curId = p.value(QStringLiteral("projectId")).toString();
        const int n = eng::canvasWidgets(window).size();
        eng::check(curId == newId && n == 1,
            QStringLiteral("reopen after save: projectId=%1 widgets=%2").arg(curId).arg(n).toLocal8Bit().constData());
    }

    // Removing the final widget is an explicit user action, not an empty
    // loader projection. It must survive canonical save and reopen.
    {
        QObject* canvas = eng::canvasItem(window);
        const QVariantList existing = eng::canvasWidgets(window);
        const QString widgetId = existing.isEmpty() ? QString()
            : existing.constFirst().toMap().value(QStringLiteral("id")).toString();
        const QVariantList removeIds{widgetId};
        const bool requested = !widgetId.isEmpty() && eng::invokeVoidArgs(
            canvas, "removeCanvasWidgetsByIds", QVariantList{QVariant(removeIds)});
        QTest::qWait(100);
        const QVariantList authorityPages = controller.editingDocument()
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("pages")).toList();
        const bool authorityEmpty = !authorityPages.isEmpty()
            && authorityPages.constFirst().toMap()
                   .value(QStringLiteral("items")).toList().isEmpty();
        const bool visiblyEmpty = eng::canvasWidgets(window).isEmpty();
        const bool dirty = window->property("projectDirty").toBool();
        const bool saved = eng::invokeVoid0(window, "saveActivePage");
        QTest::qWait(100);
        const QVariantList savedPages = controller.loadProject(newPath)
            .value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("pages")).toList();
        const bool diskEmpty = !savedPages.isEmpty()
            && savedPages.constFirst().toMap()
                   .value(QStringLiteral("items")).toList().isEmpty();
        eng::openAndLoad(window, newPath);
        const bool reopenedEmpty = eng::canvasWidgets(window).isEmpty();
        eng::check(requested && authorityEmpty && visiblyEmpty && dirty
                       && saved && diskEmpty && reopenedEmpty,
            QStringLiteral("delete final widget: requested=%1 authority=%2 canvas=%3 dirty=%4 saved=%5 disk=%6 reopened=%7")
                .arg(requested).arg(authorityEmpty).arg(visiblyEmpty).arg(dirty)
                .arg(saved).arg(diskEmpty).arg(reopenedEmpty).toLocal8Bit().constData());
    }

    // ── C 续：核对真实仓库未被污染（运行前后正式 AppData 工程库无新增）──
    const QStringList afterEng = listDir(realEngRepo);
    const QStringList afterDes = listDir(realDesignerDir);
    eng::check(beforeEng == afterEng && beforeDes == afterDes,
        QStringLiteral("no real-repo pollution: engBefore=%1 engAfter=%2 desBefore=%3 desAfter=%4")
            .arg(beforeEng.size()).arg(afterEng.size()).arg(beforeDes.size()).arg(afterDes.size()).toLocal8Bit().constData());

    std::printf(eng::g_failures == 0
        ? "NEW-PROJECT PASS (no auto-create, formal identity, first-save contract, recoverable, temp-isolated)\n"
        : "NEW-PROJECT FAIL (%d failures)\n", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
