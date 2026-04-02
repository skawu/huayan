#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QDebug>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "core/services/itagservice.h"
#include "core/services/mocktagservice.h"
#include "core/widgets/widgetfactory.h"
#include "projectdocumentcontroller.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);

    app.setApplicationName("Huayan SCADA Designer");
    app.setApplicationVersion("2.0.0");
    app.setOrganizationName("Huayan Tech");
    app.setWindowIcon(QIcon(QStringLiteral(":/shared/resources/icons/huayan_app_logo.svg")));

    MockTagService tagServiceImpl(&app);
    ITagService *tagService = &tagServiceImpl;
    WidgetFactory widgetFactory(&app);
    ProjectDocumentController projectDocumentController(&app);
    QQmlApplicationEngine engine;

    engine.rootContext()->setContextProperty("tagManager", tagService);
    engine.rootContext()->setContextProperty("widgetFactory", &widgetFactory);
    engine.rootContext()->setContextProperty("projectDocumentController", &projectDocumentController);
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));

    const QString appDir = QCoreApplication::applicationDirPath();
    engine.addImportPath(appDir);
    engine.addImportPath(appDir + QStringLiteral("/qml"));
    engine.addImportPath(appDir + QStringLiteral("/qml/plugins"));

    const QUrl url(QStringLiteral("qrc:/src/designer_shell.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && objUrl == url) {
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection
    );

    qInfo() << "Launching designer from" << url;
    qInfo() << "Application directory:" << QDir::toNativeSeparators(appDir);
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        qCritical() << "Failed to load designer UI:" << url;
        return -1;
    }

    return app.exec();
}
