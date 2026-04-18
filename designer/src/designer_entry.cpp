#include <QCoreApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QDebug>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <memory>

#include "core/services/itagservice.h"
#include "core/services/mocktagservice.h"
#include "core/services/statictagservice.h"
#include "core/services/tagservicefactory.h"
#include "core/widgets/widgetfactory.h"
#include "projectdocumentcontroller.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);

    app.setApplicationName("Huayan SCADA Designer");
    app.setApplicationVersion("2.0.0");
    app.setOrganizationName("Huayan Tech");
    app.setWindowIcon(QIcon(QStringLiteral(":/shared/resources/icons/huayan_app_logo.svg")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Huayan SCADA Designer"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("tag-backend"),
        QStringLiteral("Tag backend to use: mock or static."),
        QStringLiteral("backend"),
        QStringLiteral("mock")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("tag-file"),
        QStringLiteral("JSON tag definition file for the static backend."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-save"),
        QStringLiteral("Automation-only: save a project document to the given file path and exit."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-template"),
        QStringLiteral("Automation-only: apply the given template key before saving."),
        QStringLiteral("template")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-component"),
        QStringLiteral("Automation-only: insert the given component kind before saving."),
        QStringLiteral("component")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-field"),
        QStringLiteral("Automation-only: update the given metadata-backed field before saving."),
        QStringLiteral("field")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-value"),
        QStringLiteral("Automation-only: value used together with --automation-field."),
        QStringLiteral("value")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-binding-property"),
        QStringLiteral("Automation-only: add a simple tag binding for the given property."),
        QStringLiteral("property")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-binding-tag"),
        QStringLiteral("Automation-only: tag name used together with --automation-binding-property."),
        QStringLiteral("tag")
    ));
    parser.process(app);

    QString tagServiceError;
    std::unique_ptr<ITagService> tagService(TagServiceFactory::create(
        parser.value(QStringLiteral("tag-backend")),
        parser.value(QStringLiteral("tag-file")),
        &app,
        &tagServiceError
    ));
    if (!tagService) {
        qWarning() << "Failed to create requested tag backend:" << tagServiceError;
        qWarning() << "Falling back to mock tag backend.";
        tagService.reset(new MockTagService(&app));
    }

    qmlRegisterType<MockTagService>("Huayan.SCADA", 1, 0, "MockTagService");
    qmlRegisterType<StaticTagService>("Huayan.SCADA", 1, 0, "StaticTagService");

    WidgetFactory widgetFactory(&app);
    ProjectDocumentController projectDocumentController(&app);
    QQmlApplicationEngine engine;
    QVariantMap designerAutomation;
    if (parser.isSet(QStringLiteral("automation-save"))) {
        designerAutomation.insert(QStringLiteral("savePath"), parser.value(QStringLiteral("automation-save")));
        designerAutomation.insert(QStringLiteral("templateKey"), parser.value(QStringLiteral("automation-template")));
        designerAutomation.insert(QStringLiteral("componentKind"), parser.value(QStringLiteral("automation-component")));
        designerAutomation.insert(QStringLiteral("fieldName"), parser.value(QStringLiteral("automation-field")));
        designerAutomation.insert(QStringLiteral("fieldValue"), parser.value(QStringLiteral("automation-value")));
        designerAutomation.insert(QStringLiteral("bindingProperty"), parser.value(QStringLiteral("automation-binding-property")));
        designerAutomation.insert(QStringLiteral("bindingTag"), parser.value(QStringLiteral("automation-binding-tag")));
    }

    engine.rootContext()->setContextProperty("tagManager", tagService.get());
    engine.rootContext()->setContextProperty("widgetFactory", &widgetFactory);
    engine.rootContext()->setContextProperty("projectDocumentController", &projectDocumentController);
    engine.rootContext()->setContextProperty("designerAutomation", designerAutomation);
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));

    const QString appDir = QCoreApplication::applicationDirPath();
    engine.addImportPath(appDir);
    engine.addImportPath(appDir + QStringLiteral("/qml"));
    engine.addImportPath(appDir + QStringLiteral("/qml/plugins"));

    const QUrl url(QStringLiteral("qrc:/src/DesignerShell.qml"));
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

    tagService.release();
    return app.exec();
}
