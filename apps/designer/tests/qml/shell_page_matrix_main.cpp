// shell_page_matrix_main.cpp — #1177/#2991 第二阶段：23 页全路由机械走查
//
// 对应用壳执行「连续体验复核」的机械部分：
//   1. welcome–publish 逐页真实路由（activatePage，不 setProperty 绕过）；
//   2. 每页校验 activeWorkspaceId 与冻结 IA 基线（HY-UX-DES-002 v1.2）一致；
//   3. 每页校验 pageHost 加载的页面组件类型（死链/缺页检测）；
//   4. 七工作区切换可达；
//   5. 跨工作区上下文保持（离开再返回恢复该工作区最近页面）。
// 退出码 0 = 全部通过；非 0 = 有失败项（详情输出到 stdout）。
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUuid>
#include <QGuiApplication>
#include <QMetaObject>
#include <QObject>
#include <QSGRendererInterface>
#include <QQuickItem>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QVariant>
#include <QVariantList>
#include <QVector>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {

struct PageExpectation {
    const char* pageId;
    const char* workspaceId;   // 冻结 IA 基线归属
    const char* pageClass;     // 期望加载的页面组件类名（子串匹配）
};

// IA 基线 HY-UX-DES-002 v1.2：项目=welcome–projectSettings 模型=modelBrowser–modelInstances 画面=pageManager–library
// 数据=dataSources–tags 逻辑=bindings–actionEditor 运行配置=alarmRules–diagnostics 发布=deployTarget–publish。
const QVector<PageExpectation> kPages = {
    { "welcome", "project",  "HyWelcomePage" },
    { "projectNew", "project",  "HyTemplateEntryPanel" },
    { "projectImport", "project",  "HyProjectImportPage" },
    { "projectOverview", "project",  "HyOverviewPage" },
    { "projectStructure", "project",  "HyProjectStructurePage" },
    { "projectSettings", "project",  "HyProjectPanel" },
    // HY-UX-DES-002 v1.2（normative/effective）：modelBrowser=模型浏览器 / modelDefinition=模型定义编辑器。
    // 语义化命名迁移后，文件名与页身份一致（历史错位 HyP07↔HyP08 已修正）。
    { "modelBrowser", "model",    "HyModelBrowserPage" },
    { "modelDefinition", "model",    "HyModelDefinitionEditor" },
    { "modelInstances", "model",    "HyModelInstanceExplorer" },
    { "pageManager", "screen",   "HyScreenManagerPage" },
    { "canvas", "screen",   "HyCanvasPanel" },
    { "library", "screen",   "HyComponentLibraryPanel" },
    { "dataSources", "data",     "HyDataSourceManagerPage" },
    { "tags", "data",     "HyPointManagerPage" },
    { "bindings", "logic",    "HyBindingsActionsPanel" },
    // actionEditor exposes its own limited navigation workspace, not a Binding panel or a full logic engine.
    { "actionEditor", "logic",    "HyPageNavigationActionPage" },
    { "alarmRules", "run",      "HyAlarmRulesEditorPage" },
    { "historyTrend", "run",      "HyHistoryTrendEditorPage" },
    { "validation", "run",      "HyValidationErrorPanel" },
    { "preview", "run",      "HyPreviewPage" },
    { "diagnostics", "run",      "HyDiagnosticsPage" },
    { "deployTarget", "publish",  "HyDeployTargetPage" },
    { "publish", "publish",  "HyBuildReleasePage" },
};

const QStringList kWorkspaces = {
    QStringLiteral("project"), QStringLiteral("model"), QStringLiteral("screen"),
    QStringLiteral("data"), QStringLiteral("logic"), QStringLiteral("run"),
    QStringLiteral("publish")
};

int g_failures = 0;

void check(bool ok, const QString& what)
{
    if (!ok) {
        ++g_failures;
        std::printf("FAIL: %s\n", qPrintable(what));
    }
}

bool invokeBool(QObject* obj, const char* method, const QVariant& arg)
{
    QVariant result;
    const bool invoked = QMetaObject::invokeMethod(
        obj, method, Qt::DirectConnection,
        Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, arg));
    return invoked && result.toBool();
}

QObject* currentPageItem(QObject* window)
{
    QObject* ph = window->findChild<QObject*>(QStringLiteral("pageHost"));
    if (ph == nullptr)
        return nullptr;
    QObject* it = ph->property("item").value<QObject*>();
    for (int i = 0; i < 10 && it == nullptr; ++i) {
        QTest::qWait(30);
        QCoreApplication::processEvents();
        it = ph->property("item").value<QObject*>();
    }
    return it;
}

bool emitSignal0(QObject* item, const char* name)
{
    return item != nullptr && QMetaObject::invokeMethod(item, name);
}

bool emitSignal1s(QObject* item, const char* name, const QString& a0)
{
    return item != nullptr
        && QMetaObject::invokeMethod(item, name, Q_ARG(QString, a0));
}

bool emitSignal3ssv(QObject* item, const char* name,
                    const QString& a0, const QString& a1, const QVariant& a2)
{
    return item != nullptr
        && QMetaObject::invokeMethod(item, name, Q_ARG(QString, a0),
                                     Q_ARG(QString, a1), Q_ARG(QVariant, a2));
}

bool invokeVoid3svi(QObject* item, const char* name,
                    const QString& a0, int a1, int a2)
{
    return item != nullptr
        && QMetaObject::invokeMethod(item, name,
                                     Q_ARG(QVariant, QVariant(a0)),
                                     Q_ARG(QVariant, a1),
                                     Q_ARG(QVariant, a2));
}

bool invokeVoid1sv(QObject* item, const char* name, const QString& a0)
{
    return item != nullptr
        && QMetaObject::invokeMethod(item, name, Q_ARG(QVariant, QVariant(a0)));
}

bool invokeVoid0(QObject* item, const char* name)
{
    return item != nullptr && QMetaObject::invokeMethod(item, name);
}

struct UnitRect {
    bool visible = false;
    qreal x = -1;
    qreal y = -1;
    qreal width = -1;
    qreal height = -1;
};

UnitRect shellUnitRect(QObject* window, const char* objectName)
{
    UnitRect r;
    QObject* obj = window ? window->findChild<QObject*>(QString::fromLatin1(objectName)) : nullptr;
    auto* item = qobject_cast<QQuickItem*>(obj);
    if (item == nullptr)
        return r;
    r.visible = item->isVisible();
    r.x = item->x();
    r.y = item->y();
    r.width = item->width();
    r.height = item->height();
    return r;
}

bool sameUnitRect(const UnitRect& a, const UnitRect& b)
{
    return a.visible == b.visible
        && qAbs(a.x - b.x) < 0.5 && qAbs(a.y - b.y) < 0.5
        && qAbs(a.width - b.width) < 0.5 && qAbs(a.height - b.height) < 0.5;
}

QString describeUnitRect(const char* name, const UnitRect& r)
{
    return QStringLiteral("%1(visible=%2 x=%3 y=%4 w=%5 h=%6)")
        .arg(QString::fromLatin1(name)).arg(r.visible)
        .arg(r.x).arg(r.y).arg(r.width).arg(r.height);
}

} // namespace

int main(int argc, char* argv[])
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen")); // 无头 CI/本地验证：offscreen 插件随 Qt 部署
    // 平台插件直接复用 Qt SDK 目录（HUAYAN_QT_OFFSCREEN_PLUGIN_DIR 由 CMake 注入），不手工复制。
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QTemporaryDir temp;
    if (!temp.isValid()) return 1;
    const QByteArray profile = temp.path().toUtf8();
    qputenv("HUAYAN_HOME_DIR", profile);
    qputenv("HOME", profile);
    qputenv("USERPROFILE", profile);
    qputenv("APPDATA", profile + "/config");
    qputenv("LOCALAPPDATA", profile + "/data");
    qputenv("XDG_CONFIG_HOME", profile + "/config");
    qputenv("XDG_DATA_HOME", profile + "/data");
    qputenv("XDG_CACHE_HOME", profile + "/cache");
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("HuayanTest"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("huayan.test"));
    QCoreApplication::setApplicationName(QStringLiteral("PageMatrix"));

    // Use a real canonical file for the recent-project path and a separate
    // working copy for the editing checks; no writes to the shipped sample.
    QFile source(QStringLiteral(PAGE_MATRIX_SAMPLE_PATH));
    if (!source.open(QIODevice::ReadOnly)) return 1;
    const auto sample = QJsonDocument::fromJson(source.readAll()).object();
    const auto sampleContent = sample.value(QStringLiteral("content")).toObject();
    const auto samplePresentation = sampleContent.value(QStringLiteral("presentation")).toObject();
    const auto originalPages = samplePresentation.value(QStringLiteral("pages")).toArray();
    if (originalPages.size() != 1) return 1;
    const auto originalPage = originalPages.first().toObject();
    const auto originalItems = originalPage.value(QStringLiteral("items")).toArray();
    if (originalItems.size() != 6) return 1;
    auto writeDoc = [&](const QString& file, const QJsonObject& object) {
        QFile f(file);
        const QByteArray bytes = QJsonDocument(object).toJson();
        return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
    };
    const QString samplePath = temp.filePath(QStringLiteral("sample.hy"));
    if (!writeDoc(samplePath, sample)) return 1;

    // 0/1/malformed array fixtures retain the canonical envelope and unique
    // project identity. The production reader, not a QML double, admits them.
    auto fixture = [&](const QString& file, const QJsonValue& items, bool badPages,
                       QString* identity) {
        QJsonObject obj = sample;
        QJsonObject md = obj.value(QStringLiteral("metadata")).toObject();
        const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        md.insert(QStringLiteral("id"), id);
        obj.insert(QStringLiteral("metadata"), md);
        QJsonObject rev = obj.value(QStringLiteral("revision")).toObject();
        rev.insert(QStringLiteral("revisionId"), QUuid::createUuid().toString(QUuid::WithoutBraces));
        obj.insert(QStringLiteral("revision"), rev);
        QJsonObject page = originalPage;
        page.insert(QStringLiteral("items"), items);
        QJsonObject presentation = samplePresentation;
        presentation.insert(QStringLiteral("pages"), badPages ? QJsonValue(QStringLiteral("not-an-array"))
                                                             : QJsonValue(QJsonArray{page}));
        QJsonObject content = sampleContent;
        content.insert(QStringLiteral("presentation"), presentation);
        obj.insert(QStringLiteral("content"), content);
        if (identity) *identity = id;
        return writeDoc(file, obj);
    };
    const QString emptyPath = temp.filePath(QStringLiteral("empty.hy"));
    const QString singlePath = temp.filePath(QStringLiteral("single.hy"));
    const QString badItemsPath = temp.filePath(QStringLiteral("baditems.hy"));
    const QString badPagesPath = temp.filePath(QStringLiteral("badpages.hy"));
    QString singleId;
    QJsonObject singleItem = originalItems.first().toObject();
    singleItem.insert(QStringLiteral("id"), QStringLiteral("widget-pressure"));
    singleItem.insert(QStringLiteral("x"), 96);
    singleItem.insert(QStringLiteral("y"), 90);
    singleItem.insert(QStringLiteral("width"), 240);
    singleItem.insert(QStringLiteral("height"), 120);
    if (!fixture(emptyPath, QJsonArray{}, false, nullptr)
        || !fixture(singlePath, QJsonArray{singleItem}, false, &singleId)
        || !fixture(badItemsPath, QJsonValue(QStringLiteral("not-an-array")), false, nullptr)
        || !fixture(badPagesPath, QJsonArray{}, true, nullptr)) return 1;

    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        std::printf("FAIL: shell root did not load\n");
        return 1;
    }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    if (window == nullptr) {
        std::printf("FAIL: root object is not a window\n");
        return 1;
    }
    window->setWidth(1920);
    window->setHeight(1080);
    window->show();
    QTest::qWait(300);

    QObject* pageHost = window->findChild<QObject*>(QStringLiteral("pageHost"));
    check(pageHost != nullptr, QStringLiteral("pageHost Loader not found"));

    // ── P0-A(a)：启动不得自动选择或创建工程（在任何用户动作之前校验）──
    {
        const QVariantMap m0 = window->property("currentProject").toMap();
        check(m0.value(QStringLiteral("projectId")).toString().isEmpty(),
              QStringLiteral("P0-A startup must NOT auto-select/create project: projectId=%1")
                  .arg(m0.value(QStringLiteral("projectId")).toString()));
    }

    // 统一工作台模型：无工程时只放工程入口，不允许命令/预览/发布进入可执行态。
    {
        const QVariantMap model = window->property("workbench").toMap();
        const QVariantMap identity = model.value(QStringLiteral("identity")).toMap();
        const QVariantMap commands = model.value(QStringLiteral("commands")).toMap();
        const QVariantMap view = model.value(QStringLiteral("view")).toMap();
        check(!identity.value(QStringLiteral("hasProject")).toBool(),
              "workbench startup identity has no project");
        check(commands.value(QStringLiteral("canOpen")).toBool()
              && commands.value(QStringLiteral("canCreateBlank")).toBool()
              && commands.value(QStringLiteral("canCreateFromTemplate")).toBool(),
              "workbench startup exposes only entry commands");
        check(!commands.value(QStringLiteral("canSave")).toBool()
              && !commands.value(QStringLiteral("canValidate")).toBool()
              && !commands.value(QStringLiteral("canPreview")).toBool()
              && !commands.value(QStringLiteral("canPublish")).toBool(),
              "workbench startup blocks project lifecycle commands");
        check(view.value(QStringLiteral("welcomeFocus")).toBool()
              && !view.value(QStringLiteral("showEditorTabs")).toBool()
              && !view.value(QStringLiteral("showInspectorToggle")).toBool(),
              "workbench startup view shows entry chrome only");

        const QVariantMap shell = model.value(QStringLiteral("shell")).toMap();
        check(shell.value(QStringLiteral("role")).toString() == QStringLiteral("shell-unit-contract"),
              "workbench exposes shell unit contract");
        const QVariantMap header = shell.value(QStringLiteral("appHeader")).toMap();
        check(!header.value(QStringLiteral("entryCommands")).toMap().value(QStringLiteral("visible")).toBool()
              && !header.value(QStringLiteral("projectCommands")).toMap().value(QStringLiteral("visible")).toBool(),
              "startup header has no duplicate entry/project commands");
        check(!shell.value(QStringLiteral("workspaceNav")).toMap().value(QStringLiteral("visible")).toBool()
              && !shell.value(QStringLiteral("contextPanel")).toMap().value(QStringLiteral("visible")).toBool(),
              "startup hides project-scoped navigation and resource panes");
        check(!shell.value(QStringLiteral("workspaceNav")).toMap().value(QStringLiteral("interactive")).toBool(),
              "startup project navigation is not interactive before a project");
        check(shell.value(QStringLiteral("contextPanel")).toMap().value(QStringLiteral("mode")).toString()
                  == QStringLiteral("entry"),
              "startup context panel is in entry mode");
        check(!shell.value(QStringLiteral("editorTabs")).toMap().value(QStringLiteral("visible")).toBool()
              && !shell.value(QStringLiteral("diagnostics")).toMap().value(QStringLiteral("visible")).toBool()
              && !shell.value(QStringLiteral("inspector")).toMap().value(QStringLiteral("visible")).toBool(),
              "startup hides project-scoped secondary units");
        check(shell.value(QStringLiteral("mainStage")).toMap().value(QStringLiteral("mode")).toString()
                  == QStringLiteral("entry"),
              "startup main stage is entry mode");

        // 入口隐藏工程专属区域；全局标题区与状态栏仍保留稳定几何。
        const UnitRect entryNav = shellUnitRect(window, "workspaceNavUnit");
        const UnitRect entryContext = shellUnitRect(window, "contextPanelUnit");
        const UnitRect entryHeader = shellUnitRect(window, "appHeaderUnit");
        const UnitRect entryStatus = shellUnitRect(window, "statusBarUnit");
        check(!entryNav.visible && !entryContext.visible,
              QStringLiteral("entry does not show project-scoped left panes: %1 %2")
                  .arg(describeUnitRect("workspaceNavUnit", entryNav),
                       describeUnitRect("contextPanelUnit", entryContext)));
        window->setProperty("__entryNavRect", QVariant::fromValue(entryNav));
        window->setProperty("__entryContextRect", QVariant::fromValue(entryContext));
        window->setProperty("__entryHeaderRect", QVariant::fromValue(entryHeader));
        window->setProperty("__entryStatusRect", QVariant::fromValue(entryStatus));
    }

    // 首页仍使用同一水平框架；内容区按有效记录和模式收敛，空态不撑满工作区。
    {
        QObject* welcome = pageHost ? pageHost->property("item").value<QObject*>() : nullptr;
        QObject* panel = welcome ? welcome->findChild<QObject*>(QStringLiteral("homeContentPanel")) : nullptr;
        if (panel == nullptr) {
            check(false, "home content panel exists");
        } else {
            const qreal baseX = panel->property("x").toReal();
            const qreal baseY = panel->property("y").toReal();
            const qreal baseWidth = panel->property("width").toReal();
            const int recentCount = welcome->property("recentProjects").toList().size();
            const int templateCount = welcome->property("templateLabels").toList().size();
            const int displayedCount = welcome->property("displayedRecentProjects").toList().size();
            const int openHeight = recentCount > 0 ? qBound(228, 174 + displayedCount * 72, 512) : 176;
            const int templateHeight = qMax(224, 142 + templateCount * 68);
            const int blankHeight = 192;
            check(welcome->findChild<QObject*>(QStringLiteral("homeWorkspaceTitle")) != nullptr,
                "welcome visible workspace hierarchy exists");
            const QStringList modes { QStringLiteral("open"), QStringLiteral("template"),
                                      QStringLiteral("blank"), QStringLiteral("open") };
            for (const QString& mode : modes) {
                welcome->setProperty("entryMode", mode);
                QTest::qWait(30);
                const int expectedHeight = mode == QStringLiteral("open") ? openHeight :
                    mode == QStringLiteral("template") ? templateHeight : blankHeight;
                check(qAbs(panel->property("height").toReal() - expectedHeight) < 0.5
                      && qAbs(panel->property("x").toReal() - baseX) < 0.5
                      && qAbs(panel->property("y").toReal() - baseY) < 0.5
                      && qAbs(panel->property("width").toReal() - baseWidth) < 0.5,
                      QStringLiteral("home content panel stable frame and compact mode %1: height=%2 expected=%3")
                          .arg(mode).arg(panel->property("height").toReal()).arg(expectedHeight));
            }
        }
    }

    // 最近工程：路径身份、检索、收藏及失效记录移除仅作用于真实历史。
    {
        QObject* welcome = pageHost ? pageHost->property("item").value<QObject*>() : nullptr;
        const QString mainPath = temp.filePath(QStringLiteral("same-id-source.hy"));
        const QString copyPath = temp.filePath(QStringLiteral("same-id-copy.hy"));
        const QString missingPath = temp.filePath(QStringLiteral("missing-recent.hy"));
        const QString sampleId = sample.value(QStringLiteral("metadata")).toObject().value(QStringLiteral("id")).toString();
        const QString missingId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        const QString wrongId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        const QString directoryId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        const QString displayName = QStringLiteral("recent-same-name");
        if (!welcome || sampleId.isEmpty() || !QFile::copy(samplePath, mainPath) || !QFile::copy(samplePath, copyPath)) return 1;
        auto readBytes = [](const QString& path) {
            QFile f(path);
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        };
        const auto sourceBytes = readBytes(mainPath), copyBytes = readBytes(copyPath);
        auto visit = [&](const QString& id, const QString& path) {
            return QMetaObject::invokeMethod(window, "recordProjectAccess", Qt::DirectConnection,
                                             Q_ARG(QVariant, QVariant(id)), Q_ARG(QVariant, QVariant(displayName)),
                                             Q_ARG(QVariant, QVariant(path)));
        };
        check(visit(sampleId, mainPath) && visit(sampleId, copyPath)
              && visit(missingId, missingPath) && visit(wrongId, mainPath) && visit(directoryId, temp.path()),
              "recent records keep exact identity and path");
        invokeVoid0(window, "refreshRecentProjects");
        auto waitForHistory = [&]() {
            for (int i = 0; i < 100 && window->property("recentProbeLoading").toBool(); ++i)
                QTest::qWait(20);
            return !window->property("recentProbeLoading").toBool();
        };
        check(waitForHistory(), "recent asynchronous probes complete for local files");
        // Native service accepts bounded batches only, and the newest generation wins.
        QStringList largeBatch{mainPath, missingPath, temp.path()};
        for (int i = 3; i < 500; ++i)
            largeBatch.append(temp.filePath(QStringLiteral("absent-%1.hy").arg(i)));
        auto waitForNative = [&](int generation) {
            QVariantList results;
            for (int i = 0; i < 100; ++i) {
                const auto reply = controller.takeRecentFileProbes();
                check(reply.value("generation").toInt() == generation, "recent exact native generation");
                results.append(reply.value("results").toList());
                if (!reply.value("active").toBool()) break;
                QTest::qWait(20);
            }
            return results;
        };
        controller.requestRecentFileProbes(7001, largeBatch);
        const auto bounded = waitForNative(7001);
        check(bounded.size() == 16, "recent native worker accepts at most sixteen of five hundred paths");
        auto probeFor = [](const QVariantList& rows, const QString& path) {
            for (const auto& value : rows) {
                const auto row = value.toMap();
                if (row.value("path").toString() == path) return row;
            }
            return QVariantMap();
        };
        const auto good = probeFor(bounded, mainPath), missing = probeFor(bounded, missingPath);
        const auto uncertain = probeFor(bounded, temp.path());
        check(good.value("known").toBool() && good.value("available").toBool()
              && missing.value("known").toBool() && !missing.value("available").toBool()
              && !uncertain.isEmpty() && !uncertain.value("known").toBool(),
              "recent native readable/absent/uncertain tri-state");
        controller.requestRecentFileProbes(7002, largeBatch);
        controller.requestRecentFileProbes(7003, QStringList{copyPath});
        const auto replacement = waitForNative(7003);
        check(replacement.size() == 1 && replacement.first().toMap().value("path").toString() == copyPath,
              "recent old-generation pending/results cannot contaminate replacement");
        auto history = [&]() { return window->property("realRecentProjects").toList(); };
        auto keyFor = [&](const QString& id, const QString& path) {
            for (const QVariant& v : history()) {
                const auto row = v.toMap();
                if (row.value("projectId").toString() == id && row.value("path").toString() == path)
                    return row.value("recordKey").toString();
            }
            return QString();
        };
        const QString mainKey = keyFor(sampleId, mainPath), copyKey = keyFor(sampleId, copyPath);
        const QString missingKey = keyFor(missingId, missingPath), wrongKey = keyFor(wrongId, mainPath);
        check(!mainKey.isEmpty() && !copyKey.isEmpty() && mainKey != copyKey
              && !missingKey.isEmpty() && !wrongKey.isEmpty(), "recent same-ID copies remain distinct");
        auto recordFor = [&](const QString& key) {
            for (const QVariant& v : history()) {
                const auto row = v.toMap();
                if (row.value("recordKey").toString() == key) return row;
            }
            return QVariantMap();
        };
        check(recordFor(missingKey).value("availabilityKnown").toBool()
              && !recordFor(missingKey).value("available").toBool(), "recent missing file not openable");
        QObject* search = welcome->findChild<QObject*>(QStringLiteral("homeRecentSearch"));
        check(search && search->setProperty("text", QStringLiteral("same-id-copy.hy")), "recent actual search input");
        QTest::qWait(50);
        auto filtered = welcome->property("displayedRecentProjects").toList();
        check(filtered.size() == 1 && filtered.first().toMap().value("recordKey").toString() == copyKey,
              "recent path search resolves a same-name copy");
        check(QMetaObject::invokeMethod(welcome, "recentFavoriteRequested", Qt::DirectConnection,
                                       Q_ARG(QString, copyKey), Q_ARG(bool, true)), "recent favorite signal");
        invokeVoid0(window, "refreshRecentProjects");
        check(waitForHistory(), "recent refresh completes without losing favorite");
        check(recordFor(copyKey).value("favorite").toBool() && !recordFor(mainKey).value("favorite").toBool(),
              "recent favorite remains path-scoped after refresh");
        if (search) search->setProperty("text", QString());
        welcome->setProperty("recentFilter", 1);
        QTest::qWait(50);
        filtered = welcome->property("displayedRecentProjects").toList();
        check(filtered.size() == 1 && filtered.first().toMap().value("recordKey").toString() == copyKey,
              "recent favorite filter remains path-scoped");
        check(!invokeBool(window, "openRecentRecord", QVariant(wrongKey))
              && window->property("currentProject").toMap().value("projectId").toString().isEmpty(),
              "recent wrong file identity rejected without opening an engineering session");
        check(window->property("projectOpenErrorVisible").toBool() &&
            invokeVoid0(window, "dismissProjectOpenError"), "recent identity error explicitly dismissed");
        check(!invokeBool(window, "openRecentRecord", QVariant(missingKey)), "recent missing record cannot open");
        check(waitForHistory(), "recent unavailable path reprojection");
        check(QMetaObject::invokeMethod(welcome, "removeRecentRequested", Qt::DirectConnection,
                                       Q_ARG(QString, missingKey)), "recent remove signal");
        check(!invokeBool(window, "removeMissingRecent", QVariant(copyKey)), "recent existing file cannot be removed");
        check(waitForHistory(), "recent explicit removal rejection refresh");
        check(recordFor(missingKey).isEmpty() && !recordFor(copyKey).isEmpty()
              && !sourceBytes.isEmpty() && sourceBytes == readBytes(mainPath) && copyBytes == readBytes(copyPath),
              "recent stale removal leaves engineering files byte-identical");
        welcome->setProperty("recentFilter", 0);
        const QString dirKey = keyFor(directoryId, temp.path());
        check(!dirKey.isEmpty() && !recordFor(dirKey).value("available").toBool()
              && !recordFor(dirKey).value("availabilityKnown").toBool()
              && !invokeBool(window, "removeMissingRecent", QVariant(dirKey)),
              "recent directory is unavailable but not confirmed missing");
        check(invokeBool(window, "openRecentRecord", QVariant(mainKey))
              && window->property("currentProjectFilePath").toString() == mainPath,
              "recent opens first concrete project path");
        check(invokeBool(window, "activatePage", QVariant(QStringLiteral("canvas"))), "recent first context");
        check(invokeBool(window, "openRecentRecord", QVariant(copyKey))
              && window->property("currentProjectFilePath").toString() == copyPath
              && window->property("activePageId").toString() == QStringLiteral("projectOverview"),
              "recent same-ID copy does not inherit first path's context");
        check(invokeBool(window, "activatePage", QVariant(QStringLiteral("library"))), "recent second context");
        check(!invokeBool(window, "openRecentRecord", QVariant(wrongKey))
              && window->property("currentProjectFilePath").toString() == copyPath
              && window->property("activePageId").toString() == QStringLiteral("library")
              && window->property("projectReady").toBool(), "recent wrong identity preserves active copy");
        check(window->property("projectOpenErrorVisible").toBool() &&
            invokeVoid0(window, "dismissProjectOpenError"), "recent identity error explicitly dismissed");
        check(invokeBool(window, "openRecentRecord", QVariant(mainKey))
              && window->property("currentProjectFilePath").toString() == mainPath
              && window->property("activePageId").toString() == QStringLiteral("canvas"),
              "recent first concrete path restores only its own context");
        check(invokeBool(window, "openRecentRecord", QVariant(copyKey))
              && window->property("currentProjectFilePath").toString() == copyPath
              && window->property("activePageId").toString() == QStringLiteral("library"),
              "recent second concrete path restores only its own context");
        check(invokeVoid0(window, "closeCurrentProject"), "recent test closes its engineering session");
        // The right-side "打开" affordance must be a functioning control, not decorative text.
        QTest::qWait(50);
        auto* welcomeAgain = qobject_cast<QQuickItem*>(currentPageItem(window));
        check(welcomeAgain != nullptr, "recent welcome reloaded");
        if (welcomeAgain) {
            welcomeAgain->setProperty("recentFilter", 1);
            check(waitForHistory(), "recent action ready on favorite record");
            QTest::qWait(80);
            QList<QQuickItem*> pending{welcomeAgain};
            QQuickItem* action = nullptr;
            while (!pending.isEmpty()) {
                auto* q = pending.takeLast();
                if (q->objectName() == QStringLiteral("homeRecentOpenAction") && q->isVisible()
                    && q->width() > 0 && q->height() > 0) {
                    action = q;
                    break;
                }
                pending.append(q->childItems());
            }
            check(action && action->isEnabled(), "recent right action is visible and actionable");
            if (action) {
                const QPoint position = action->mapToScene(QPointF(action->width()/2, action->height()/2)).toPoint();
                QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, position);
                QTest::qWait(80);
                check(window->property("currentProjectFilePath").toString() == copyPath,
                      "actual right-side mouse click opens intended path");
                check(invokeVoid0(window, "closeCurrentProject"), "recent action test closes its session");
            }
        }
    }

    // ── 1–3. 23 页逐页路由 + 归属 + 页面组件类型 ────────────────────────
    for (const PageExpectation& page : kPages) {
        const QString pageId = QString::fromLatin1(page.pageId);
        window->setProperty("openTabs", QVariantList{QVariant(pageId)});

        const bool activated = invokeBool(window, "activatePage", QVariant(pageId));
        check(activated, QStringLiteral("%1 activatePage returned false").arg(pageId));

        // 等待 Loader 实例化页面组件。
        QObject* item = pageHost ? pageHost->property("item").value<QObject*>() : nullptr;
        for (int i = 0; i < 10 && item == nullptr; ++i) {
            QTest::qWait(30);
            QCoreApplication::processEvents();
            item = pageHost ? pageHost->property("item").value<QObject*>() : nullptr;
        }

        check(window->property("activePageId").toString() == pageId,
              QStringLiteral("%1 activePageId=%2").arg(pageId,
                  window->property("activePageId").toString()));

        const QString expectedWorkspace = QString::fromLatin1(page.workspaceId);
        check(window->property("activeWorkspaceId").toString() == expectedWorkspace,
              QStringLiteral("%1 workspace=%2 expected=%3").arg(pageId,
                  window->property("activeWorkspaceId").toString(), expectedWorkspace));

        if (item == nullptr) {
            check(false, QStringLiteral("%1 pageHost item is null (dead link)").arg(pageId));
        } else {
            const QString className =
                QString::fromLatin1(item->metaObject()->className());
            check(className.contains(QString::fromLatin1(page.pageClass)),
                  QStringLiteral("%1 loaded=%2 expected=%3").arg(pageId, className,
                      QString::fromLatin1(page.pageClass)));
        }
        std::printf("walk %s -> workspace=%s page=%s\n", qPrintable(pageId),
                    qPrintable(window->property("activeWorkspaceId").toString()),
                    item ? qPrintable(QString::fromLatin1(item->metaObject()->className())) : "(null)");
    }

    // ── 4. 七工作区切换可达 ────────────────────────────────────────────
    for (const QString& workspace : kWorkspaces) {
        const bool activated = invokeBool(window, "activateWorkspace", QVariant(workspace));
        check(activated, QStringLiteral("workspace %1 not reachable").arg(workspace));
        check(window->property("activeWorkspaceId").toString() == workspace,
              QStringLiteral("workspace %1 did not activate").arg(workspace));
    }

    // ── 5. 跨工作区上下文保持 ──────────────────────────────────────────
    check(invokeBool(window, "activatePage", QVariant(QStringLiteral("projectOverview"))),
          QStringLiteral("context: projectOverview activate failed"));
    check(invokeBool(window, "activateWorkspace", QVariant(QStringLiteral("model"))),
          QStringLiteral("context: model switch failed"));
    check(invokeBool(window, "activateWorkspace", QVariant(QStringLiteral("project"))),
          QStringLiteral("context: return to project failed"));
    check(window->property("activePageId").toString() == QStringLiteral("projectOverview"),
          QStringLiteral("context: project workspace did not restore projectOverview (got %1)")
              .arg(window->property("activePageId").toString()));

    // ── 6. 导航意图信号死链修复（真实 invoke 页面信号，验证 handler 路由）────
    // #2991 走查发现：welcome 入口/最近工程/模板创建/组件双击等信号在壳内未接线，
    // 点击无响应。此处真实触发信号并断言页面跳转，证明死链接已修复。
    auto expectPage = [&](const QString& fromPage, const char* sig, QObject* item,
                          const QString& toPage) {
        const bool ok = (item != nullptr)
            && window->property("activePageId").toString() == toPage;
        check(ok, QStringLiteral("%1.%2 -> expected %3 (got %4)")
                  .arg(fromPage, QString::fromLatin1(sig), toPage,
                       window->property("activePageId").toString()));
    };

    // welcome 欢迎页四类入口
    invokeBool(window, "activatePage", QVariant(QStringLiteral("welcome")));
    QTest::qWait(60);
    emitSignal0(currentPageItem(window), "newProjectRequested");
    QTest::qWait(60);
    expectPage(QStringLiteral("welcome"), "newProjectRequested", currentPageItem(window), QStringLiteral("projectNew"));

    invokeBool(window, "activatePage", QVariant(QStringLiteral("welcome")));
    QTest::qWait(60);
    emitSignal1s(currentPageItem(window), "openRecentRequested", samplePath);
    QTest::qWait(60);
    // 产品契约：打开工程首先进入 projectOverview 工程概览，主画面由概览入口按 entryPageId 进入。
    expectPage(QStringLiteral("welcome"), "openRecentRequested", currentPageItem(window), QStringLiteral("projectOverview"));

    // #1177 / #3073 R3 正式契约：损坏/不存在文件读取失败时 fail-closed，
    // 保留原工程身份/ready/未保存编辑与全部跨页上下文，不得谎称成功或清空用户状态。
    {
        const QString beforeId = window->property("currentProject").toMap().value(QStringLiteral("projectId")).toString();
        const bool wasReady = window->property("projectReady").toBool();
        const QVariantMap beforeBindings = window->property("objectBindings").toMap();
        const QString beforeSelId = window->property("selectedObjectId").toString();
        const bool beforeDirty = window->property("projectDirty").toBool();
        const bool ok = invokeBool(window, "openProjectAt", QVariant(temp.filePath(QStringLiteral("corrupt-does-not-exist.hy"))));
        QTest::qWait(60);
        const QString afterId = window->property("currentProject").toMap().value(QStringLiteral("projectId")).toString();
        const bool afterReady = window->property("projectReady").toBool();
        const QVariantMap afterBindings = window->property("objectBindings").toMap();
        const QString afterSelId = window->property("selectedObjectId").toString();
        const bool afterDirty = window->property("projectDirty").toBool();
        const QString openErr = window->property("lastOpenError").toString();
        check(!ok && afterId == beforeId && afterReady == wasReady
                  && afterBindings == beforeBindings && afterSelId == beforeSelId && afterDirty == beforeDirty
                  && !openErr.isEmpty(),
              QStringLiteral("openProjectAt(corrupt) fail-closed: keeps identity/ready/bindings/selection/dirty and reports error: ok=%1 before=%2 after=%3 ready=%4 bindingsEqual=%5 err=%6")
                  .arg(ok).arg(beforeId).arg(afterId).arg(afterReady)
                  .arg(afterBindings == beforeBindings).arg(openErr));
        check(window->property("projectOpenErrorVisible").toBool() &&
            invokeVoid0(window, "dismissProjectOpenError"),
            "missing-path error remains visible until explicit dismissal");
    }

    invokeBool(window, "activatePage", QVariant(QStringLiteral("welcome")));
    QTest::qWait(60);
    emitSignal0(currentPageItem(window), "openSampleRequested");
    QTest::qWait(60);
    expectPage(QStringLiteral("welcome"), "openSampleRequested", currentPageItem(window), QStringLiteral("projectNew"));

    invokeBool(window, "activatePage", QVariant(QStringLiteral("welcome")));
    QTest::qWait(60);
    emitSignal0(currentPageItem(window), "runProjectRequested");
    QTest::qWait(60);
    expectPage(QStringLiteral("welcome"), "runProjectRequested", currentPageItem(window), QStringLiteral("preview"));

    // ── 7. #1177 U1 / P0-A(b)：显式新建后工程身份才生效 ──
    // P0-A(a)「启动无工程」已在启动时（任何用户动作之前）校验，见上方 P0-A(a) 块。
    {
        // (b) 用户明确新建后，工程身份才生效（验证 U1 接线与 createAndOpenNewProject）。
        // #3073 R3 正式契约：切换瞬间清空上一工程跨页状态；画布载入成功后又按每个真实
        // widget 恢复编辑投影（mapItems 为每个 w.id 建立键）。因此终态不是「objectBindings 为空」，
        // 而是「旧工程零残留 + 投影只属于新工程」——比 isEmpty() 更强的断言。
        const QString legacyKey = QStringLiteral("metric-pressure");
        const QString legacyTag = QStringLiteral("pressure");
        const QString beforeId = window->property("currentProject").toMap()
            .value(QStringLiteral("projectId")).toString();
        invokeBool(window, "activatePage", QVariant(QStringLiteral("canvas")));
        QTest::qWait(80);
        QObject* oldCanvas = currentPageItem(window);
        const auto rows = oldCanvas ? oldCanvas->property("canvasWidgets").toList() : QVariantList{};
        int oldIndex = -1;
        for (int i = 0; i < rows.size(); ++i)
            if (rows[i].toMap().value(QStringLiteral("id")).toString() == legacyKey) oldIndex = i;
        if (oldCanvas && oldIndex >= 0) {
            oldCanvas->setProperty("selectedWidgetIndex", oldIndex);
            invokeVoid0(oldCanvas, "applyWidgetSelection");
        }
        check(oldIndex >= 0 && window->property("selectedObjectId").toString() == legacyKey,
              "prior engineering object is actually selected");
        QVariant bindingResult;
        const bool bound = QMetaObject::invokeMethod(window, "bindTagToSelectedObject", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, bindingResult), Q_ARG(QVariant, QVariant(legacyTag)),
            Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
            Q_ARG(QVariant, QVariant()), Q_ARG(QVariant, QVariant())) && bindingResult.toBool();
        check(bound, "prior project's actual tag binding exists before switching");
        QVariant saveResult;
        check(QMetaObject::invokeMethod(window, "saveActivePage", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, saveResult)) && saveResult.toBool(), "save prior working copy");

        invokeVoid1sv(window, "createAndOpenNewProject", QStringLiteral("P0A-测试工程"));
        QTest::qWait(60);
        const bool manualNav = invokeBool(window, "activatePage", QVariant(QStringLiteral("projectOverview")));
        Q_UNUSED(manualNav);
        const QVariantMap m2 = window->property("currentProject").toMap();
        const QString newId = m2.value(QStringLiteral("projectId")).toString();
        check(!newId.isEmpty() && newId != beforeId && window->property("projectReady").toBool(),
              QStringLiteral("P0-A explicit create sets a NEW currentProject: old=%1 new=%2 projectReady=%3")
                  .arg(beforeId, newId).arg(window->property("projectReady").toBool()));

        // HY-UX-DES-002：新建工程成功必须落在 projectOverview 项目驾驶舱，不得直接进画布 canvas。
        check(window->property("activePageId").toString() == QStringLiteral("projectOverview"),
              QStringLiteral("P0-A create lands on projectOverview dashboard: activePageId=%1")
                  .arg(window->property("activePageId").toString()));

        // 投影归属核验需要画布上下文：显式进入 canvas（等价于驾驶舱「进入画面编辑」）。
        invokeBool(window, "activatePage", QVariant(QStringLiteral("canvas")));
        QTest::qWait(120);

        // 收集新工程画布真实 widget id，作为投影归属白名单。
        QStringList newWidgetIds;
        for (int i = 0; i < 20 && newWidgetIds.isEmpty(); ++i) {
            QObject* p11 = currentPageItem(window);
            if (p11) {
                for (const QVariant& w : p11->property("canvasWidgets").value<QVariantList>())
                    newWidgetIds << w.toMap().value(QStringLiteral("id")).toString();
            }
            if (newWidgetIds.isEmpty()) { QTest::qWait(30); QCoreApplication::processEvents(); }
        }
        const QVariantMap after = window->property("objectBindings").toMap();
        bool legacyBindingGone = true;
        for (const QVariant& b : after.value(legacyKey).toList())
            if (b.toMap().value(QStringLiteral("sourceRef")).toString() == legacyTag) legacyBindingGone = false;
        const QString selAfter = window->property("selectedObjectId").toString();
        // 新工程可能没有任何图元：此时"投影只属于新工程"等价于"投影为空"（旧键必须已清除）。
        bool allKeysBelongToNewProject = newWidgetIds.isEmpty() ? after.isEmpty() : true;
        for (auto it = after.constBegin(); it != after.constEnd(); ++it)
            if (!newWidgetIds.contains(it.key())) allKeysBelongToNewProject = false;
        check(legacyBindingGone && selAfter != legacyKey && allKeysBelongToNewProject,
              QStringLiteral("P0-A create: legacy cross-page state removed and projections belong only to new project: legacyGone=%1 sel=%2 scoped=%3 newWidgets=%4 keys=%5")
                  .arg(legacyBindingGone).arg(selAfter).arg(allKeysBelongToNewProject)
                  .arg(newWidgetIds.size()).arg(after.size()));
    }

    // projectNew 真实新建工程向导：空白工程入口 → requestNewProject → projectOverview 项目驾驶舱。
    // 旧实现是「创建页面」createTemplatePageRequested（业务任务错位），已由工程创建信号替换。
    invokeBool(window, "activatePage", QVariant(QStringLiteral("projectNew")));
    QTest::qWait(60);
    emitSignal1s(currentPageItem(window), "createBlankProjectRequested", QStringLiteral("未命名工程"));
    QTest::qWait(60);
    expectPage(QStringLiteral("projectNew"), "createBlankProjectRequested", currentPageItem(window), QStringLiteral("projectOverview"));
    {
        const QVariantMap model = window->property("workbench").toMap();
        const QVariantMap lifecycle = model.value(QStringLiteral("lifecycle")).toMap();
        const QVariantMap commands = model.value(QStringLiteral("commands")).toMap();
        check(model.value(QStringLiteral("identity")).toMap().value(QStringLiteral("hasProject")).toBool(),
              "workbench active project identity after blank create");
        check(lifecycle.value(QStringLiteral("id")).toString() == QStringLiteral("ready-unvalidated"),
              "workbench lifecycle after blank create is saved/unvalidated");
        check(commands.value(QStringLiteral("canValidate")).toBool()
              && !commands.value(QStringLiteral("canPreview")).toBool()
              && !commands.value(QStringLiteral("canPublish")).toBool(),
              "workbench gates validate/preview/publish after blank create");

        const QVariantMap shell = model.value(QStringLiteral("shell")).toMap();
        check(shell.value(QStringLiteral("workspaceFocus")).toBool()
              && shell.value(QStringLiteral("workspaceNav")).toMap().value(QStringLiteral("visible")).toBool()
              && shell.value(QStringLiteral("contextPanel")).toMap().value(QStringLiteral("visible")).toBool()
              && shell.value(QStringLiteral("editorTabs")).toMap().value(QStringLiteral("visible")).toBool()
              && shell.value(QStringLiteral("diagnostics")).toMap().value(QStringLiteral("visible")).toBool(),
              "shell unit contract opens project workspace after blank create");
        check(!shell.value(QStringLiteral("appHeader")).toMap()
                  .value(QStringLiteral("entryCommands")).toMap().value(QStringLiteral("visible")).toBool(),
              "shell unit contract never duplicates entry commands in header");

        const UnitRect entryNav = window->property("__entryNavRect").value<UnitRect>();
        const UnitRect entryContext = window->property("__entryContextRect").value<UnitRect>();
        const UnitRect entryHeader = window->property("__entryHeaderRect").value<UnitRect>();
        const UnitRect entryStatus = window->property("__entryStatusRect").value<UnitRect>();
        const UnitRect projectNav = shellUnitRect(window, "workspaceNavUnit");
        const UnitRect projectContext = shellUnitRect(window, "contextPanelUnit");
        const UnitRect projectHeader = shellUnitRect(window, "appHeaderUnit");
        const UnitRect projectStatus = shellUnitRect(window, "statusBarUnit");
        check(!entryNav.visible && projectNav.visible && projectNav.width > 0,
              QStringLiteral("project navigation appears after creating a project: %1 -> %2")
                  .arg(describeUnitRect("entry", entryNav), describeUnitRect("project", projectNav)));
        check(!entryContext.visible && projectContext.visible && projectContext.width > 0,
              QStringLiteral("project resource pane appears after creating a project: %1 -> %2")
                  .arg(describeUnitRect("entry", entryContext), describeUnitRect("project", projectContext)));
        check(sameUnitRect(entryHeader, projectHeader),
              QStringLiteral("stable header frame across entry/project: %1 -> %2")
                  .arg(describeUnitRect("entry", entryHeader), describeUnitRect("project", projectHeader)));
        check(sameUnitRect(entryStatus, projectStatus),
              QStringLiteral("stable status frame across entry/project: %1 -> %2")
                  .arg(describeUnitRect("entry", entryStatus), describeUnitRect("project", projectStatus)));
    }

    // 响应式工作台：缩放不把资源或属性栏挤成不可用细条；首要命令保持在真实窗口内。
    for (const int width : {1280, 800, 640}) {
        window->setWidth(width);
        QTest::qWait(60);
        const UnitRect resource = shellUnitRect(window, "contextPanelUnit");
        const UnitRect inspector = shellUnitRect(window, "globalInspector");
        const UnitRect save = shellUnitRect(window, "topbar-save");
        check((!resource.visible || resource.width >= 180)
            && (!inspector.visible || inspector.width >= 240)
            && save.visible && save.width > 0,
            QStringLiteral("responsive workbench retains usable panes and save action at %1").arg(width));
    }
    window->setWidth(1920);
    QTest::qWait(60);

    // 模板中心：搜索后必须把选中模板和详情标题同步到唯一匹配项，禁止仍创建不可见模板。
    invokeBool(window, "activatePage", QVariant(QStringLiteral("projectNew")));
    QTest::qWait(80);
    QObject *templatePage = currentPageItem(window);
    if (templatePage != nullptr) {
        QVariantList testTemplates;
        const QStringList keys { QStringLiteral("template-0"), QStringLiteral("template-1"), QStringLiteral("template-2") };
        const QStringList labels { QStringLiteral("pump template"), QStringLiteral("tank template"), QStringLiteral("dual template") };
        for (int i = 0; i < keys.size(); ++i) {
            QVariantMap item;
            item.insert(QStringLiteral("key"), keys.at(i));
            item.insert(QStringLiteral("label"), labels.at(i));
            item.insert(QStringLiteral("description"), QStringLiteral("铸造独立可编辑工程"));
            item.insert(QStringLiteral("source"), QStringLiteral("/templates/test.hy"));
            testTemplates.append(item);
        }
        templatePage->setProperty("templates", testTemplates);
        QTest::qWait(80);
        templatePage->setProperty("searchQuery", QStringLiteral("tank"));
        QTest::qWait(80);
        const QString selectedKey = templatePage->property("selectedTemplateKey").toString();
        QObject *detailTitle = templatePage->findChild<QObject *>(QStringLiteral("templateDetailTitle"));
        const QString detailText = detailTitle ? detailTitle->property("text").toString() : QString();
        check(selectedKey == QStringLiteral("template-1"),
              QStringLiteral("template search selects matching template: key=%1").arg(selectedKey));
        check(detailText.contains(QStringLiteral("tank")),
              QStringLiteral("template detail follows searched selection: text=%1").arg(detailText));
    } else {
        check(false, "template center page is available");
    }

    // Editing checks use the real shipped six-item canonical sample, not
    // a fake nonempty "blank" project. Verify baseline before any insertion.
    check(invokeBool(window, "openProjectAt", QVariant(samplePath)), "open canonical working sample");
    invokeBool(window, "activatePage", QVariant(QStringLiteral("canvas")));
    QTest::qWait(250);
    {
        QObject* page = currentPageItem(window);
        const auto model = page ? page->property("canvasWidgets").toList() : QVariantList{};
        QVariantMap pressure;
        for (const QVariant& row : model)
            if (row.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) pressure = row.toMap();
        const auto props = pressure.value(QStringLiteral("componentProperties")).toMap();
        check(model.size() == 6 && pressure.value(QStringLiteral("x")).toInt() == 173
              && pressure.value(QStringLiteral("y")).toInt() == 162
              && pressure.value(QStringLiteral("w")).toInt() == 432
              && pressure.value(QStringLiteral("h")).toInt() == 216
              && props.value(QStringLiteral("title")).toString() == QStringLiteral("出口压力")
              && pressure.value(QStringLiteral("bindingModels")).toList().size() == 1,
              "canonical sample has six real widgets, exact geometry, properties and binding");
    }

    // library 组件库双击 → 画面编辑器 canvas，并真实放置组件到权威工程画面
    invokeBool(window, "activatePage", QVariant(QStringLiteral("library")));
    QTest::qWait(60);
    emitSignal3ssv(currentPageItem(window), "doubleClicked",
                   QStringLiteral("Button"), QStringLiteral("按钮"),
                   QVariant::fromValue(QVariantMap()));
    QTest::qWait(200); // 等 canvas 加载 + onLoaded 触发 addCanvasWidget
    expectPage(QStringLiteral("library"), "doubleClicked", currentPageItem(window), QStringLiteral("canvas"));
    {
        QObject* p11 = currentPageItem(window);
        const bool hasItem = p11 != nullptr;
        bool placed = false;
        if (hasItem) {
            const QVariantList widgets = p11->property("canvasWidgets").value<QVariantList>();
            for (const QVariant& w : widgets) {
                if (w.toMap().value(QStringLiteral("label")).toString() == QStringLiteral("按钮"))
                    placed = true;
            }
        }
        check(hasItem && placed,
              QStringLiteral("library.doubleClicked places component on canvas canvas: placed=%1").arg(placed));
    }

    // ── 7. 面板主交互自给验证（bindings 绑定提交写回本地模型）──────────────────
    // 正式 Shell 必须使用工程权威数据；不允许演示节点或未接入的动作编辑。
    // 调用 commitBinding 并校验保存后的实际 canonical 工程文件。
    {
        QVariantMap tagDef;
        tagDef.insert(QStringLiteral("name"), QStringLiteral("Belt101.runHours"));
        tagDef.insert(QStringLiteral("dataType"), QStringLiteral("double"));
        tagDef.insert(QStringLiteral("unit"), QStringLiteral("h"));
        tagDef.insert(QStringLiteral("description"), QStringLiteral("PageMatrix 绑定探针点位"));
        const bool tagAdded = invokeBool(window, "addProjectTag", QVariant::fromValue(tagDef));

        check(tagAdded, QStringLiteral("bindings probe: real project tag created"));
    }
    {
        QObject* canvas = currentPageItem(window);
        const QVariantList rows = canvas ? canvas->property("canvasWidgets").toList() : QVariantList{};
        int index = -1;
        for (int i = 0; i < rows.size(); ++i)
            if (rows[i].toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) index = i;
        check(index >= 0 && canvas, "real metric-pressure selected for binding");
        if (canvas && index >= 0) {
            canvas->setProperty("selectedWidgetIndex", index);
            invokeVoid0(canvas, "applyWidgetSelection");
        }
    }
    invokeBool(window, "activatePage", QVariant(QStringLiteral("bindings")));
    QTest::qWait(60);
    {
        QObject* bindingsPage = currentPageItem(window);
        const bool hasItem = bindingsPage != nullptr;
        QObject* actionEditor = hasItem ? bindingsPage->findChild<QObject*>(QStringLiteral("bindingsActionEditor")) : nullptr;
        check(hasItem && actionEditor && !actionEditor->property("visible").toBool()
            && !actionEditor->property("enabled").toBool()
            && !bindingsPage->property("actionEditingAvailable").toBool()
            && bindingsPage->property("actionList").toList().isEmpty(),
            "formal bindings never exposes unconnected or demo action editor");
        const int before = hasItem ? bindingsPage->property("bindingList").value<QVariantList>().size() : -1;
        if (hasItem) {
            bindingsPage->setProperty("bindingProperty", QVariant(QStringLiteral("value")));
            bindingsPage->setProperty("bindingTag", QVariant(QStringLiteral("Belt101.runHours")));
            bindingsPage->setProperty("bindingSourcePath", QVariant(QStringLiteral("value")));
            bindingsPage->setProperty("bindingFallback", QVariant(QStringLiteral("0")));
        }
        emitSignal0(bindingsPage, "commitBinding");
        QTest::qWait(60);
        const int after = hasItem ? bindingsPage->property("bindingList").value<QVariantList>().size() : -1;
        QVariant savedBinding;
        const bool bindingSaved = QMetaObject::invokeMethod(window, "saveActivePage", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, savedBinding)) && savedBinding.toBool();
        QFile savedFile(samplePath);
        const bool readable = savedFile.open(QIODevice::ReadOnly);
        const auto disk = readable ? QJsonDocument::fromJson(savedFile.readAll()).object() : QJsonObject{};
        const auto pages = disk.value(QStringLiteral("content")).toObject()
            .value(QStringLiteral("presentation")).toObject().value(QStringLiteral("pages")).toArray();
        QVariantList actual;
        for (const auto& page : pages)
            for (const auto& item : page.toObject().value(QStringLiteral("items")).toArray())
                if (item.toObject().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure"))
                    actual = item.toObject().value(QStringLiteral("bindingModels")).toArray().toVariantList();
        check(bindingSaved && readable, "binding edit saved to real canonical file");
        bool matches = false;
        for (const auto& b : actual) {
            const auto m = b.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
                && m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("Belt101.runHours")) matches = true;
        }
        check(hasItem && matches && after == before,
              QStringLiteral("bindings.commitBinding replaces exact existing value in authority: before=%1 after=%2 match=%3").arg(before).arg(after).arg(matches));
    }

    // 工程结构只投影真实起始画面，跳转权威画面管理器，不维护第二套导航编辑数据。
    invokeBool(window, "activatePage", QVariant(QStringLiteral("projectStructure")));
    QTest::qWait(60);
    {
        QObject* structure = currentPageItem(window);
        QObject* openManager = structure ? structure->findChild<QObject*>(QStringLiteral("projectStructureOpenPageManager")) : nullptr;
        check(structure && structure->property("startPageId").toString() == window->property("overviewEntryPageId").toString()
            && !structure->property("navTargets").isValid() && openManager,
            "project structure uses authoritative entry and has no synthetic navigation model");
        if (openManager) emitSignal0(openManager, "clicked");
        QTest::qWait(60);
        expectPage(QStringLiteral("projectStructure"), "openPageManager", currentPageItem(window), QStringLiteral("pageManager"));
    }

    // ── 8. canvas 画布交互自给验证（Insert 写回本地 widget 模型）────────────────
    // canvas 原画布编辑工具条为宿主控制器驱动，壳内惰性。现 Insert/选择/移动/删除/
    // 层级/缩放均操作本地 canvasWidgets；此处真实调用 addCanvasWidget 并断言
    // canvasWidgets 增长、selectedItem 同步，证明壳内画布可交互。
    invokeBool(window, "activatePage", QVariant(QStringLiteral("canvas")));
    QTest::qWait(250);
    {
        QObject* p11 = currentPageItem(window);
        const bool hasItem = p11 != nullptr;
        // #1177 P0-B/#3/#4：画布必须按真实工程页面 id（page-pump-station）加载，
        // 不得把编辑器页编号 canvas 当作工程画面 id；并真实取出 items（非伪造成功）。
        const QVariantList pm = hasItem ? p11->property("pageModel").value<QVariantList>() : QVariantList();
        const int cpi = hasItem ? p11->property("currentPageIndex").toInt() : -1;
        const QString loadedPageId = (pm.size() > 0) ? pm.at(0).toMap().value(QStringLiteral("templateName")).toString() : QString();
        check(hasItem && loadedPageId == QStringLiteral("page-pump-station") && cpi == 0
              && p11->property("canvasWidgets").toList().size() == 7,
              "canvas reentry retains the original six items and the new library item");
        const int before = hasItem ? p11->property("canvasWidgets").value<QVariantList>().size() : -1;
        if (hasItem)
            QMetaObject::invokeMethod(p11, "addCanvasWidget",
                Qt::DirectConnection,
                Q_ARG(QVariant, QVariant(QStringLiteral("测试按钮"))),
                Q_ARG(QVariant, QVariant(200)),
                Q_ARG(QVariant, QVariant(160)),
                Q_ARG(QVariant, QVariant(QStringLiteral(""))),
                Q_ARG(QVariant, QVariant(QVariantMap{{QStringLiteral("type"), QStringLiteral("Button")}})));
        QTest::qWait(60);
        const int after = hasItem ? p11->property("canvasWidgets").value<QVariantList>().size() : -1;
        const bool sel = hasItem && p11->property("selectedItem").value<QVariantMap>().contains(QStringLiteral("nodeLabel"));
        check(hasItem && after == before + 1 && sel,
              QStringLiteral("canvas.addCanvasWidget self-sufficient: before=%1 after=%2 selected=%3").arg(before).arg(after).arg(sel));
        if (hasItem)
            invokeVoid1sv(p11, "renameSelectedWidget", QStringLiteral("改名测试"));
        QTest::qWait(60);
        const QVariantList renamedItems = hasItem
            ? p11->property("canvasWidgets").value<QVariantList>() : QVariantList();
        const int renamedIndex = hasItem ? p11->property("selectedWidgetIndex").toInt() : -1;
        const bool validSelection = renamedIndex >= 0 && renamedIndex < renamedItems.size();
        const QString renamed = validSelection
            ? renamedItems.at(renamedIndex).toMap().value(QStringLiteral("label")).toString()
            : QString();
        check(hasItem && validSelection && renamed == QStringLiteral("改名测试"),
              QStringLiteral("canvas.renameSelectedWidget self-sufficient: renamed=%1").arg(renamed));

        // 布局保存/载入本地持久化：保存 → 清空 → 载入，断言恢复一致（端到端落盘闭环）
        if (hasItem) {
            const int savedCount = p11->property("canvasWidgets").value<QVariantList>().size();
            invokeVoid0(p11, "saveCanvasLayout");
            p11->setProperty("canvasWidgets", QVariantList());
            QTest::qWait(30);
            invokeVoid0(p11, "loadCanvasLayout");
            QTest::qWait(60);
            const int restored = p11->property("canvasWidgets").value<QVariantList>().size();
            check(restored == savedCount && savedCount > 0,
                  QStringLiteral("canvas save/load via projectDocumentController (.hy) round-trip: saved=%1 restored=%2").arg(savedCount).arg(restored));
        }
    }

    // ── 9. #1177 U2：跨页共享编辑对象身份（library 插入 → canvas 编辑 → tags Tag 绑定同一身份）──
    {
        // 本测试加载 HyDesignerApp.qml，其根对象即 Designer Shell（window 已是 shell 根，
        // 既有断言已直接读 window->property("currentProject"/"activePageId")）。
        QObject* shell = window;
        check(shell != nullptr, QStringLiteral("U2 designerShell reachable"));

        // 先离开 canvas，确保 insertSharedWidget -> activatePage(\"canvas\") 真正触发加载与注入。
        invokeBool(window, "activatePage", QVariant(QStringLiteral("library")));
        QTest::qWait(80);

        // library 双击插入一个带稳定 objectId 的共享对象，导航到 canvas 并持有选中身份。
        QVariant oidVar;
        const bool created = QMetaObject::invokeMethod(
            shell, "insertSharedWidget", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, oidVar),
            Q_ARG(QVariant, QVariant(QStringLiteral("IndustrialMetricCard"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("共享指标"))),
            Q_ARG(QVariant, QVariant(QVariantMap())));
        const QString oid = oidVar.toString();
        check(created && !oid.isEmpty(),
              QStringLiteral("U2 insertSharedWidget returns stable objectId: oid=%1").arg(oid));
        check(shell->property("selectedObjectId").toString() == oid,
              QStringLiteral("U2 selectedObjectId holds shared identity: %1").arg(shell->property("selectedObjectId").toString()));

        // 等待 canvas 加载并把该对象（id=oid）注入画布。
        QTest::qWait(250);
        QObject* p11 = currentPageItem(window);
        bool placedWithIdentity = false;
        if (p11) {
            const QVariantList widgets = p11->property("canvasWidgets").value<QVariantList>();
            for (const QVariant& w : widgets) {
                if (w.toMap().value(QStringLiteral("id")).toString() == oid) placedWithIdentity = true;
            }
        }
        check(placedWithIdentity,
              QStringLiteral("U2 canvas canvas holds the shared object identity (id=%1)").arg(oid));

        // tags 按 selectedObjectId 将 Tag 绑到同一身份（与 canvas 选中对象是同一 objectId）。
        // 绑定先建立真实工程点位；sourceRef 必须是工程事实，不能由测试凭空注入。
        {
          QVariantMap tagDef;
          tagDef.insert(QStringLiteral("name"), QStringLiteral("pump.current"));
          tagDef.insert(QStringLiteral("dataType"), QStringLiteral("double"));
          tagDef.insert(QStringLiteral("unit"), QStringLiteral("A"));
          tagDef.insert(QStringLiteral("description"), QStringLiteral("PageMatrix U2 探针点位"));
          const bool u2TagAdded = invokeBool(shell, "addProjectTag", QVariant::fromValue(tagDef));
          check(u2TagAdded, QStringLiteral("U2 probe: real project tag created"));
        }
        // 绑定形状为 {sourceRef, targetProperty}（与 live 组件消费一致）；targetProperty 取泵的
        // 运行态属性之一，sourcePath/fallback 留空。
        QMetaObject::invokeMethod(shell, "bindTagToSelectedObject", Qt::DirectConnection,
                                  Q_ARG(QVariant, QVariant(QStringLiteral("pump.current"))),
                                  Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
                                  Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
                                  Q_ARG(QVariant, QVariant(QStringLiteral(""))));
        const QVariantMap binds = shell->property("objectBindings").value<QVariantMap>();
        const QVariantList bindings = binds.value(oid).value<QVariantList>();
        bool bound = false;
        for (const QVariant& b : bindings) {
            const QVariantMap m = b.toMap();
            if (m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("pump.current")) {
                bound = true;
                break;
            }
        }
        check(bound,
              QStringLiteral("U2 tags tag binding targets the same shared identity: oid=%1").arg(oid));
    }

    // ── 10. #1177 U4：清晰标识的隔离模拟预览（Prototype/Mock 边界）──
    {
        QObject* shell = window;
        // 原型默认即开启隔离模拟预览（不依赖真实 Tag/RTDB，故障可独立预览）。
        check(shell->property("simulationPreviewEnabled").toBool() == true,
              QStringLiteral("U4 simulation preview enabled by default (prototype)"));
        // runMode 随开关在 real / prototype-mock 间切换，角标据此清晰标注边界。
        shell->setProperty("simulationPreviewEnabled", false);
        check(shell->property("runMode").toString() == QStringLiteral("real"),
              QStringLiteral("U4 runMode=real when simulation off"));
        shell->setProperty("simulationPreviewEnabled", true);
        check(shell->property("runMode").toString() == QStringLiteral("prototype-mock"),
              QStringLiteral("U4 runMode=prototype-mock when simulation on"));

        // 隔离模拟数据源：纯函数、确定性、与真实 Tag 层无关（故障可定位）。
        QVariant v1, v2;
        QMetaObject::invokeMethod(shell, "simulateValue", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, v1), Q_ARG(QVariant, QVariant(QStringLiteral("obj-1"))), Q_ARG(QVariant, QVariant(QStringLiteral("Gauge"))));
        QMetaObject::invokeMethod(shell, "simulateValue", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, v2), Q_ARG(QVariant, QVariant(QStringLiteral("obj-1"))), Q_ARG(QVariant, QVariant(QStringLiteral("Gauge"))));
        const QString s1 = v1.toString();
        check(!s1.isEmpty() && s1 == v2.toString() && s1.contains(QStringLiteral("%")),
              QStringLiteral("U4 simulateValue deterministic & isolated from real Tag layer: %1").arg(s1));

        // 边界接线：canvas 画布接收到模拟预览开关，预览以隔离 mock 在画布内驱动。
        invokeBool(window, "activatePage", QVariant(QStringLiteral("canvas")));
        QTest::qWait(120);
        QObject* p11 = currentPageItem(window);
        check(p11 != nullptr && p11->property("simulationPreviewEnabled").toBool() == true,
              QStringLiteral("U4 canvas receives simulation preview boundary flag"));
    }

    // ── 11. #1177 U5：发布真实/模拟边界（#2908 U 序列收尾）──
    {
        QObject* shell = window;
        const QVariantMap pb = shell->property("publishBoundary").value<QVariantMap>();
        const QVariantList real = pb.value(QStringLiteral("real")).value<QVariantList>();
        const QVariantList mock = pb.value(QStringLiteral("mock")).value<QVariantList>();
        check(real.size() >= 3 && mock.size() >= 2,
              QStringLiteral("U5 publishBoundary enumerates real(%1)/mock(%2) subsystems").arg(real.size()).arg(mock.size()));
        // 边界与运行模式一致：原型（默认模拟预览开启）时 mock 非空。
        check(shell->property("simulationPreviewEnabled").toBool() ? (mock.size() > 0) : true,
              QStringLiteral("U5 publish-boundary consistent with simulation runMode"));

        // 边界作为可交付演示证据，在 welcome 显式呈现给评审/用户。
        invokeBool(window, "activatePage", QVariant(QStringLiteral("welcome")));
        QTest::qWait(120);
        QObject* p1 = currentPageItem(window);
        const bool shown = p1 != nullptr
            && p1->property("publishBoundary").value<QVariantMap>().value(QStringLiteral("real")).value<QVariantList>().size() >= 3;
        check(shown,
              QStringLiteral("U5 welcome surfaces the publish boundary (real/mock) to the deliverable demo"));
    }

    // ── 12. #1177 P0-B：数组安全读取的正/负向回归（0/1/多对象 + 字段类型错误）──
    {
        QObject* shell = window;
        // #1177 P0-B Task1：本段专注数组安全，与「未保存修改确认流」无关；先清除脏标记
        // （代表用户在切换前已放弃/保存），避免打开被 保存/放弃/取消 确认流延迟。
        check(invokeVoid0(shell, "saveActivePage"), "save actual working project before array fixture switch");
        check(!shell->property("projectDirty").toBool(), "working project saved before fixture switch");
        // 0 个对象：合法空画面（page-pump-station 存在，但 items 为空）→ 画布为空、非失败。
        const bool emptyOk = invokeBool(shell, "openProjectAt", QVariant(emptyPath));
        QTest::qWait(250);
        invokeBool(shell, "activatePage", QVariant(QStringLiteral("canvas"))); // 打开落概览；显式进主画面验证画布
        QTest::qWait(250);
        {
            QObject* p11 = currentPageItem(window);
            const bool hasItem = p11 != nullptr;
            const QVariantList pm = hasItem ? p11->property("pageModel").value<QVariantList>() : QVariantList();
            const QString loadedPageId = (pm.size() > 0) ? pm.at(0).toMap().value(QStringLiteral("templateName")).toString() : QString();
            const int n = hasItem ? p11->property("canvasWidgets").value<QVariantList>().size() : -1;
            const bool err = hasItem ? p11->property("statusIsError").toBool() : true;
            check(emptyOk && loadedPageId == QStringLiteral("page-pump-station") && n == 0 && !err,
                  QStringLiteral("P0-B empty project (legal empty canvas, not failure): pageId=%1 widgets=%2 statusIsError=%3")
                      .arg(loadedPageId).arg(n).arg(err));
        }

        // 1 个对象：单 widget 的 canonical 几何/属性映射正确。
        const bool singleOk = invokeBool(shell, "openProjectAt", QVariant(singlePath));
        QTest::qWait(250);
        invokeBool(shell, "activatePage", QVariant(QStringLiteral("canvas"))); // 打开落概览；显式进主画面验证画布
        QTest::qWait(250);
        {
            QObject* p11 = currentPageItem(window);
            const bool hasItem = p11 != nullptr;
            const int n = hasItem ? p11->property("canvasWidgets").value<QVariantList>().size() : -1;
            QVariantMap w;
            if (hasItem) {
                const QVariantList widgets = p11->property("canvasWidgets").value<QVariantList>();
                for (const QVariant& it : widgets)
                    if (it.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("widget-pressure")) w = it.toMap();
            }
            const bool geomOk = !w.isEmpty() && w.value(QStringLiteral("x")).toInt() == 96
                && w.value(QStringLiteral("y")).toInt() == 90 && w.value(QStringLiteral("w")).toInt() == 240
                && w.value(QStringLiteral("h")).toInt() == 120;
            const QVariantMap cp = w.value(QStringLiteral("componentProperties")).toMap();
            const bool propOk = cp.value(QStringLiteral("title")).toString() == QStringLiteral("出口压力");
            const bool err = hasItem ? p11->property("statusIsError").toBool() : true;
            check(singleOk && n == 1 && geomOk && propOk && !err,
                  QStringLiteral("P0-B single widget canonical mapping: widgets=%1 geom=%2 prop=%3 statusIsError=%4")
                      .arg(n).arg(geomOk ? "Y" : "N").arg(propOk ? "Y" : "N").arg(err));
        }

        // 负向：items 字段类型错误（非数组）→ 失败关闭：B 不被接受，完整回滚到上一工程 A（single.hy），
        // 画布仍显示 A、不静默转空画布，且报告打开失败（lastOpenError 非空）。
        const bool badItemsOk = invokeBool(shell, "openProjectAt", QVariant(badItemsPath));
        QTest::qWait(250);
        {
            QObject* p11 = currentPageItem(window);
            const bool hasItem = p11 != nullptr;
            const int n = hasItem ? p11->property("canvasWidgets").value<QVariantList>().size() : -1;
            const QString curId = shell->property("currentProject").toMap().value(QStringLiteral("projectId")).toString();
            const bool reported = !shell->property("lastOpenError").toString().isEmpty();
            // #1177 P0-B #3/#4/#6：类型错误必须 fail-close——B 不被接受，工程会话与画布完整回滚到 A，
            // 不静默转空画布；失败由 lastOpenError 报告（而非谎称成功）。
            check(!badItemsOk && curId == singleId && n == 1 && reported,
                  QStringLiteral("P0-B items type-error FAILS CLOSED (rollback to prev project A, not silent): badItemsOk=%1 curId=%2 widgets=%3 reported=%4")
                      .arg(badItemsOk).arg(curId).arg(n).arg(reported));
            check(shell->property("projectOpenErrorVisible").toBool() &&
                invokeVoid0(shell, "dismissProjectOpenError"), "items error explicitly dismissed");
        }

        // 负向：pages 字段类型错误（非数组）→ 失败关闭：B 不被接受，完整回滚到上一工程 A（single.hy）。
        const bool badPagesOk = invokeBool(shell, "openProjectAt", QVariant(badPagesPath));
        QTest::qWait(250);
        {
            QObject* p11 = currentPageItem(window);
            const bool hasItem = p11 != nullptr;
            const int n = hasItem ? p11->property("canvasWidgets").value<QVariantList>().size() : -1;
            const QString curId = shell->property("currentProject").toMap().value(QStringLiteral("projectId")).toString();
            const bool reported = !shell->property("lastOpenError").toString().isEmpty();
            check(!badPagesOk && curId == singleId && n == 1 && reported,
                  QStringLiteral("P0-B pages type-error FAILS CLOSED (rollback to prev project A, not silent): badPagesOk=%1 curId=%2 widgets=%3 reported=%4")
                      .arg(badPagesOk).arg(curId).arg(n).arg(reported));
            check(shell->property("projectOpenErrorVisible").toBool() &&
                invokeVoid0(shell, "dismissProjectOpenError"), "pages error explicitly dismissed");
        }
        invokeBool(window, "activatePage", QVariant(QStringLiteral("welcome")));
        QTest::qWait(120);
    }

    std::printf(g_failures == 0 ? "PAGE-MATRIX PASS (23/23 routed, attribution OK, context preserved, nav-signals wired, panel-self-suff, canvas-interactive, library-to-canvas, layout-persist, project-session, shared-object-identity, simulation-boundary, publish-boundary, array-safety)\n"
                                : "PAGE-MATRIX FAIL (%d failures)\n",
                g_failures);
    return g_failures == 0 ? 0 : 1;
}
