// 模型先行的 UI 入口契约：四类资源入口必须导航到正确页面与分区。
// 锁定 PR #3109「模型先行不可发现」缺陷：卡片/分类头调用 openModelCategory 后，
// Shell 必须切到 modelDefinition/modelInstances，并写入对应 pendingModelSection。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QMetaObject>
#include <QObject>
#include <QSGRendererInterface>
#include <QQuickItem>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QString>
#include <QTest>
#include <QVariant>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {
int failures = 0;
void check(bool ok, const QString& what)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", qPrintable(what));
    if (!ok) ++failures;
}

bool invokeVoid(QObject* obj, const char* method, const QVariant& arg)
{
    return QMetaObject::invokeMethod(obj, method, Qt::DirectConnection,
                                     Q_ARG(QVariant, arg));
}

QString prop(QObject* obj, const char* name)
{
    return obj ? obj->property(name).toString() : QString();
}

QString currentPageClass(QQuickWindow* window)
{
    // pageHost 是 Shell 内 id 为 pageHost 的 Loader；其 item 属性是当前页面根对象。
    QObject* host = window->findChild<QObject*>(QStringLiteral("pageHost"));
    QObject* page = host ? host->property("item").value<QObject*>() : nullptr;
    return page ? QString::fromLatin1(page->metaObject()->className()) : QString();
}
}

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        std::printf("FAIL: shell did not load\n");
        return 1;
    }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    QObject* shell = engine.rootObjects().constFirst();
    window->setWidth(1920);
    window->setHeight(1080);
    window->show();
    QTest::qWait(250);

    struct Case { const char* category; const char* page; const char* section; };
    const Case cases[] = {
        { "industrialObjectType",    "modelDefinition", "objectType" },
        { "industrialAppDefinition", "modelDefinition", "applicationDefinition" },
        { "industrialObject",        "modelInstances",  "objectInstance" },
        { "industrialApp",           "modelInstances",  "applicationInstance" },
    };
    for (const Case& c : cases) {
        const bool invoked = invokeVoid(shell, "openModelCategory", QVariant(QString::fromLatin1(c.category)));
        check(invoked, QStringLiteral("openModelCategory(%1) invoked").arg(c.category));
        QTest::qWait(80);
        check(prop(shell, "activePageId") == QLatin1String(c.page),
              QStringLiteral("%1 routes to %2").arg(c.category, c.page));
        check(prop(shell, "activeWorkspaceId") == QStringLiteral("model"),
              QStringLiteral("%1 keeps model workspace").arg(c.category));
        check(prop(shell, "pendingModelSection") == QLatin1String(c.section),
              QStringLiteral("%1 focuses section %2").arg(c.category, c.section));
        const QString className = currentPageClass(window);
        const bool expectedClass = className.contains(
            QLatin1String(c.page) == QLatin1String("modelDefinition")
                ? QStringLiteral("HyModelDefinitionEditor") : QStringLiteral("HyModelInstanceExplorer"));
        check(expectedClass, QStringLiteral("%1 loads expected editor (%2)").arg(c.category, className));
    }
    return failures == 0 ? 0 : 1;
}
