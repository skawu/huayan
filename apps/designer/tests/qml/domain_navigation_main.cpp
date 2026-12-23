// 领域导航意图专项：用真实生产壳驱动「实例影响 → 定位画面对象 → 问题回到对象 → 绑定编辑器」
// 的连续业务流。测试只通过 navigateTo(intent, context) 驱动，Pxx 仅作为兼容路由结果的断言。
// 证据边界：offscreen、真实 QML/Controller；非人工可见 GUI 验收。
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QGuiApplication>
#include <QMetaObject>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QTimer>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <functional>
#include <iostream>

#include "projectdocumentcontroller.h"

namespace {
void spin(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

bool waitUntil(const std::function<bool()> &ready, int timeoutMs)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        if (ready()) return true;
        spin(50);
    }
    return ready();
}

bool step(QObject *root, const char *name, const QString &intent, const QVariantMap &ctx)
{
    QVariant result;
    const bool ok = QMetaObject::invokeMethod(root, "navigateTo",
        Q_RETURN_ARG(QVariant, result),
        Q_ARG(QVariant, QVariant(intent)),
        Q_ARG(QVariant, QVariant::fromValue(ctx)));
    const bool pass = ok && result.toBool();
    std::printf("%s %s :: intent=%s ok=%d result=%s\n", pass ? "[PASS]" : "[FAIL]",
                name, intent, ok, result.toString().toUtf8().constData());
    return pass;
}

bool check(bool cond, const char *name, const QString &detail)
{
    std::printf("%s %s :: %s\n", cond ? "[PASS]" : "[FAIL]", name,
                detail.toUtf8().constData());
    return cond;
}
} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        std::printf("FAIL: shell did not load\n");
        return 1;
    }
    QObject *root = engine.rootObjects().constFirst();
    if (!root || root->objectName() != QStringLiteral("HyDesignerShell")) {
        std::printf("FAIL: root not HyDesignerShell\n");
        return 1;
    }

    const QString work = QDir::tempPath() + QStringLiteral("/domain-navigation-pump.hy");
    QFile::remove(work);
    if (!QFile::copy(QStringLiteral(PUMP_SAMPLE_PATH), work)) {
        std::printf("FAIL: cannot copy pump sample\n");
        return 1;
    }

    bool all = true;
    QVariant openResult;
    const bool openOk = QMetaObject::invokeMethod(root, "openProjectAt",
        Q_RETURN_ARG(QVariant, openResult), Q_ARG(QVariant, QVariant(work)));
    spin(250);
    all &= check(openOk && openResult.toBool() && root->property("projectReady").toBool(),
                 "open-copy", "real pump copy loaded through ProjectDocumentController");
    const QString entry = root->property("overviewEntryPageId").toString();

    QVariantMap noCtx;
    all &= step(root, "navigate-model-instances", "model.instances", noCtx);
    spin(250);
    QObject *host = root->findChild<QObject *>(QStringLiteral("pageHost"));
    QObject *hostItem = host ? host->property("item").value<QObject *>() : nullptr;
    const QString className = hostItem ? QString::fromLatin1(hostItem->metaObject()->className()) : QString();
    all &= check(root->property("activePageId").toString() == QStringLiteral("modelInstances")
                     && className.contains(QStringLiteral("HyModelInstanceExplorer")),
                 "compat-route-p09",
                 QString("page=%1 type=%2").arg(root->property("activePageId").toString(), className));
    QVariant instances;
    const bool gotInstances = QMetaObject::invokeMethod(root, "projectModelInstances",
        Q_RETURN_ARG(QVariant, instances));
    all &= check(gotInstances && instances.toList().size() > 0,
                 "all-project-instance-projection",
                 QString("instances=%1").arg(instances.toList().size()));

    QVariantMap locate;
    locate.insert(QStringLiteral("screenId"), entry);
    locate.insert(QStringLiteral("widgetId"), QStringLiteral("pump-01"));
    all &= step(root, "locate-instance", "model.instance.locate", locate);
    waitUntil([&]() {
        return root->property("selectedObjectId").toString() == QStringLiteral("pump-01");
    }, 3000);
    QObject *canvasHost = root->findChild<QObject *>(QStringLiteral("pageHost"));
    QObject *canvas = canvasHost ? canvasHost->property("item").value<QObject *>() : nullptr;
    const QString loaded = canvas
        ? canvas->property("pageModel").toList().value(0).toMap()
              .value(QStringLiteral("templateName")).toString()
        : QString();
    all &= check(root->property("activePageId").toString() == QStringLiteral("canvas")
                     && loaded == entry
                     && root->property("selectedObjectId").toString() == QStringLiteral("pump-01"),
                 "locate-returns-to-owning-screen",
                 QString("page=%1 screen=%2 entry=%3 selected=%4")
                     .arg(root->property("activePageId").toString(), loaded, entry,
                          root->property("selectedObjectId").toString()));

    // 回程不得把用户手动视口重置为自动适应，也不能丢掉画布选择。
    QObject *viewportHost = root->findChild<QObject *>(QStringLiteral("pageHost"));
    QObject *manualCanvas = viewportHost ? viewportHost->property("item").value<QObject *>() : nullptr;
    const bool viewportReady = manualCanvas && manualCanvas->property("canvasZoom").isValid();
    if (viewportReady) {
        manualCanvas->setProperty("fitMode", false);
        manualCanvas->setProperty("canvasZoom", 173);
        manualCanvas->setProperty("canvasPanX", 37.0);
        manualCanvas->setProperty("canvasPanY", -19.0);
    }
    all &= check(viewportReady, "manual-viewport-set",
                 QString("ready=%1").arg(viewportReady ? 1 : 0));
    all &= step(root, "leave-canvas-for-model", "model.instances", noCtx);
    spin(300);
    all &= step(root, "return-canvas-with-location", "model.instance.locate", locate);
    waitUntil([&]() {
        return root->property("selectedObjectId").toString() == QStringLiteral("pump-01");
    }, 3000);
    QObject *returnHost = root->findChild<QObject *>(QStringLiteral("pageHost"));
    QObject *returnedCanvas = returnHost ? returnHost->property("item").value<QObject *>() : nullptr;
    const QVariantMap restoredSelection = returnedCanvas
        ? returnedCanvas->property("selectedWidget").toMap() : QVariantMap();
    all &= check(returnedCanvas
                     && returnedCanvas->property("canvasZoom").toInt() == 173
                     && qAbs(returnedCanvas->property("canvasPanX").toDouble() - 37.0) < 0.01
                     && qAbs(returnedCanvas->property("canvasPanY").toDouble() + 19.0) < 0.01
                     && !returnedCanvas->property("fitMode").toBool(),
                 "return-canvas-restores-manual-viewport",
                 QString("zoom=%1 pan=%2,%3 fit=%4")
                     .arg(returnedCanvas ? returnedCanvas->property("canvasZoom").toInt() : -1)
                     .arg(returnedCanvas ? returnedCanvas->property("canvasPanX").toDouble() : 0.0)
                     .arg(returnedCanvas ? returnedCanvas->property("canvasPanY").toDouble() : 0.0)
                     .arg(returnedCanvas && returnedCanvas->property("fitMode").toBool() ? 1 : 0));
    all &= check(restoredSelection.value(QStringLiteral("id")).toString() == QStringLiteral("pump-01"),
                 "return-canvas-restores-widget-selection",
                 QString("selected=%1").arg(restoredSelection.value(QStringLiteral("id")).toString()));

    QVariantMap issue;
    issue.insert(QStringLiteral("pageId"), entry);
    issue.insert(QStringLiteral("objectId"), QStringLiteral("pump-01"));
    all &= step(root, "navigate-validation-issue", "validation.issue", issue);
    spin(250);
    all &= check(root->property("activePageId").toString() == QStringLiteral("canvas")
                     && root->property("selectedObjectId").toString() == QStringLiteral("pump-01")
                     && root->property("activeInspectorTab").toString() == QStringLiteral("binding"),
                 "validation-issue-returns-to-object",
                 QString("page=%1 selected=%2 tab=%3")
                     .arg(root->property("activePageId").toString(),
                          root->property("selectedObjectId").toString(),
                          root->property("activeInspectorTab").toString()));

    QVariantMap bindingCtx;
    bindingCtx.insert(QStringLiteral("widgetId"), QStringLiteral("pump-01"));
    all &= step(root, "navigate-binding-editor", "bindings", bindingCtx);
    spin(250);
    all &= check(root->property("activePageId").toString() == QStringLiteral("bindings")
                     && root->property("selectedObjectId").toString() == QStringLiteral("pump-01"),
                 "compat-route-bindings",
                 QString("page=%1 selected=%2")
                     .arg(root->property("activePageId").toString(),
                          root->property("selectedObjectId").toString()));

    // 画面工作区承载表现类型定义与图元实例/升级：同一 library 页按稳定子模式切换，
    // 页面组件由 Shell 注入 domain，表现定义不从模型工作区入口重复进入。
    QVariantMap presentationDefinitionCtx;
    presentationDefinitionCtx.insert(QStringLiteral("libraryMode"), QStringLiteral("presentationDefinition"));
    all &= step(root, "navigate-presentation-definition", "component.library", presentationDefinitionCtx);
    spin(300);
    QObject *libraryHost = root->findChild<QObject *>(QStringLiteral("pageHost"));
    QObject *libraryPage = libraryHost ? libraryHost->property("item").value<QObject *>() : nullptr;
    QObject *definitionEditor = nullptr;
    if (libraryPage) {
        const auto children = libraryPage->findChildren<QObject *>();
        for (QObject *child : children) {
            if (QString(child->metaObject()->className()).contains(QStringLiteral("HyModelDefinitionEditor"))) {
                definitionEditor = child;
                break;
            }
        }
    }
    all &= check(root->property("activePageId").toString() == QStringLiteral("library")
                     && root->property("libraryMode").toString() == QStringLiteral("presentationDefinition")
                     && definitionEditor
                     && definitionEditor->property("domain").toString() == QStringLiteral("presentation"),
                 "presentation-definition-routed-to-screen-workspace",
                 QString("page=%1 mode=%2").arg(root->property("activePageId").toString(),
                                                root->property("libraryMode").toString()));

    QVariantMap presentationInstancesCtx;
    presentationInstancesCtx.insert(QStringLiteral("libraryMode"), QStringLiteral("presentationInstances"));
    all &= step(root, "navigate-presentation-instances", "component.library", presentationInstancesCtx);
    spin(300);
    QObject *instancePage = nullptr;
    QObject *instanceEditor = nullptr;
    if (libraryHost) instancePage = libraryHost->property("item").value<QObject *>();
    if (instancePage) {
        const auto children = instancePage->findChildren<QObject *>();
        for (QObject *child : children) {
            if (QString(child->metaObject()->className()).contains(QStringLiteral("HyModelInstanceExplorer"))) {
                instanceEditor = child;
                break;
            }
        }
    }
    all &= check(root->property("libraryMode").toString() == QStringLiteral("presentationInstances")
                     && instanceEditor
                     && instanceEditor->property("domain").toString() == QStringLiteral("screen"),
                 "presentation-instances-routed-to-screen-workspace",
                 QString("mode=%1").arg(root->property("libraryMode").toString()));

    std::printf("%s\n", all ? "DOMAIN_NAVIGATION_PASS" : "DOMAIN_NAVIGATION_FAIL");
    return all ? 0 : 1;
}
