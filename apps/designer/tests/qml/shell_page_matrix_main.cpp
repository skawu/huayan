// shell_page_matrix_main.cpp — #1177/#2991 第二阶段：23 页全路由机械走查
//
// 对应用壳执行「连续体验复核」的机械部分：
//   1. P01–P23 逐页真实路由（activatePage，不 setProperty 绕过）；
//   2. 每页校验 activeWorkspaceId 与冻结 IA 基线（HY-UX-DES-002 v1.2）一致；
//   3. 每页校验 pageHost 加载的页面组件类型（死链/缺页检测）；
//   4. 七工作区切换可达；
//   5. 跨工作区上下文保持（离开再返回恢复该工作区最近页面）。
// 退出码 0 = 全部通过；非 0 = 有失败项（详情输出到 stdout）。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QMetaObject>
#include <QObject>
#include <QSGRendererInterface>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QVariant>
#include <QVariantList>
#include <QVector>
#include <cstdio>

namespace {

struct PageExpectation {
    const char* pageId;
    const char* workspaceId;   // 冻结 IA 基线归属
    const char* pageClass;     // 期望加载的页面组件类名（子串匹配）
};

// IA 基线 HY-UX-DES-002 v1.2：项目=P01–P06 模型=P07–P09 画面=P10–P12
// 数据=P13–P14 逻辑=P15–P16 运行配置=P17–P21 发布=P22–P23。
const QVector<PageExpectation> kPages = {
    { "P01", "project",  "DesignerWelcomePage" },
    { "P02", "project",  "DesignerTemplateEntryPanel" },
    { "P03", "project",  "HyP03ImportMigrationPage" },
    { "P04", "project",  "DesignerOverviewPage" },
    { "P05", "project",  "HyP05StructureNavPage" },
    { "P06", "project",  "DesignerProjectPanel" },
    { "P07", "model",    "DesignerDeviceModelPrototype" },
    { "P08", "model",    "DesignerDeviceModelPrototype" },
    { "P09", "model",    "DesignerDeviceModelPrototype" },
    { "P10", "screen",   "HyP10PageManagerPage" },
    { "P11", "screen",   "DesignerCanvasPanel" },
    { "P12", "screen",   "ComponentLibraryPanel" },
    { "P13", "data",     "HyP13DataSourcePage" },
    { "P14", "data",     "DesignerPointImportPrototype" },
    { "P15", "logic",    "DesignerBindingsActionsPanel" },
    { "P16", "logic",    "DesignerBindingsActionsPanel" },
    { "P17", "run",      "HyP17AlarmRulesPage" },
    { "P18", "run",      "HyP18HistoryTrendPage" },
    { "P19", "run",      "ValidationErrorPanel" },
    { "P20", "run",      "HyP20PreviewSimulationPage" },
    { "P21", "run",      "HyP21OnlineDiagnosticsPage" },
    { "P22", "publish",  "HyP22DeployTargetPage" },
    { "P23", "publish",  "HyP23BuildReleasePage" },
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

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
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
    check(invokeBool(window, "activatePage", QVariant(QStringLiteral("P04"))),
          QStringLiteral("context: P04 activate failed"));
    check(invokeBool(window, "activateWorkspace", QVariant(QStringLiteral("model"))),
          QStringLiteral("context: model switch failed"));
    check(invokeBool(window, "activateWorkspace", QVariant(QStringLiteral("project"))),
          QStringLiteral("context: return to project failed"));
    check(window->property("activePageId").toString() == QStringLiteral("P04"),
          QStringLiteral("context: project workspace did not restore P04 (got %1)")
              .arg(window->property("activePageId").toString()));

    std::printf(g_failures == 0 ? "PAGE-MATRIX PASS (23/23 routed, attribution OK, context preserved)\n"
                                : "PAGE-MATRIX FAIL (%d failures)\n",
                g_failures);
    return g_failures == 0 ? 0 : 1;
}
