#include <QGuiApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QIcon>
#include <QQuickWindow>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QTextStream>
#include <QtGui/QWindow>

#include "core/services/itagservice.h"
#include "core/services/mocktagservice.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/statictagservice.h"
#include "core/services/tagservicefactory.h"
#include "core/services/impl/bindingengine.h"
#include "core/services/impl/actionexecutor.h"
#include "core/services/impl/flowruntime.h"
#include "core/project/projectdocument.h"
#include "core/project/projectfilereader.h"
#include "core/project/projecttagmodel.h"
#include "core/widgets/widgetfactory.h"

/**
 * @file main.cpp
 * @brief Huayan SCADA 运行时应用程序入口
 * 
 * 实现了SCADA运行时的应用程序入口点，初始化监控环境
 * 注册监控相关类型，设置数据绑定，启动运行时应用
 * 
 * 启动状态机（由 HyRuntimeApp.qml 管理）：
 *   welcome  →  loading  →  running
 *                              ↓
 *                           error
 */

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc, argv);
    const QString startupLogPath = QDir::temp().filePath(QStringLiteral("huayan-runtime-startup.log"));
    auto appendStartupLog = [&startupLogPath](const QString &message) {
        QFile file(startupLogPath);
        if (file.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream stream(&file);
            stream << message << Qt::endl;
        }
    };
    QFile::remove(startupLogPath);
    appendStartupLog(QStringLiteral("runtime startup"));
    
    // 设置应用程序属性
    app.setApplicationName("Huayan SCADA Runtime");
    app.setApplicationVersion("V1.0.0.0");
    app.setOrganizationName("Huayan Tech");

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Huayan SCADA Runtime"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("project"),
        QStringLiteral("Load a Huayan project JSON file."),
        QStringLiteral("file")
    ));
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
    parser.process(app);
    
    // 创建QML引擎
    QQmlApplicationEngine engine;
    WidgetFactory widgetFactory(&app);

    QVariantMap projectDocument;
    ProjectDocument document;
    ProjectModel project;
    bool projectLoaded = false;
    QString projectErrorMessage;
    if (parser.isSet(QStringLiteral("project"))) {
        const QString projectPath = parser.value(QStringLiteral("project"));
        if (ProjectFileReader::readProjectDocument(projectPath, &document, &projectErrorMessage)) {
            projectLoaded = true;
            project = document.project;
            projectDocument = document.toVariantMap();
            qInfo() << "Loaded runtime project document from" << projectPath
                    << "with" << project.pages.size() << "page(s)";
        } else if (ProjectFileReader::readProject(projectPath, &project, &projectErrorMessage)) {
            projectLoaded = true;
            projectDocument = project.toVariantMap();
            qInfo() << "Loaded runtime project legacy format from" << projectPath
                    << "with" << project.pages.size() << "page(s)";
        } else {
            qWarning() << "Failed to load runtime project from" << projectPath << ":" << projectErrorMessage;
        }
    }

    QString tagServiceError;
    ITagService *tagService = nullptr;

    if (projectLoaded && !parser.isSet(QStringLiteral("tag-backend")) && !project.tags.isEmpty()) {
        auto *staticTagService = new StaticTagService(&app);
        QVariantList projectTags;
        for (const ProjectTagModel &tag : project.tags) {
            projectTags.append(tag.toVariantMap());
        }

        if (staticTagService->loadFromVariantList(projectTags, &tagServiceError)) {
            tagService = staticTagService;
            qInfo() << "Using project-defined static tag set with" << project.tags.size() << "tag(s)";
        } else {
            delete staticTagService;
        }
    }

    if (!tagService) {
        tagService = TagServiceFactory::create(
            parser.value(QStringLiteral("tag-backend")),
            parser.value(QStringLiteral("tag-file")),
            &app,
            &tagServiceError
        );
    }

    if (!tagService) {
        qWarning() << "Failed to create requested tag backend:" << tagServiceError;
        qWarning() << "Falling back to mock tag backend.";
        tagService = new MockTagService(&app);
    }

    qmlRegisterType<MockTagService>("Huayan.SCADA", 1, 0, "MockTagService");
    qmlRegisterType<StaticTagService>("Huayan.SCADA", 1, 0, "StaticTagService");

    // ── 创建核心服务：RuntimeDataBridge ──────────────────────
    auto *runtimeDataBridge = new RuntimeDataBridge(tagService, &app);

    // ── 创建核心服务：BindingEngine（数据流入口）─────────────
    auto *bindingEngine = new BindingEngine(&app);
    bindingEngine->setDataBridge(runtimeDataBridge);

    // ── 创建核心服务：ActionExecutor（事件流出口）────────────
    auto *actionExecutor = new ActionExecutor(&app);
    actionExecutor->setDataBridge(runtimeDataBridge);

    // ── 创建核心服务：FlowRuntime（数据流运行时调度）─────────
    auto *flowRuntime = new FlowRuntime(bindingEngine, actionExecutor, runtimeDataBridge, &app);
    flowRuntime->initialize();

    qInfo() << "Core services initialized:"
            << "RuntimeDataBridge =" << runtimeDataBridge
            << "BindingEngine =" << bindingEngine
            << "ActionExecutor =" << actionExecutor
            << "FlowRuntime =" << flowRuntime;

    engine.rootContext()->setContextProperty("tagManager", tagService);
    engine.rootContext()->setContextProperty("runtimeDataBridge", runtimeDataBridge);
    engine.rootContext()->setContextProperty("bindingEngine", bindingEngine);
    engine.rootContext()->setContextProperty("actionExecutor", actionExecutor);
    engine.rootContext()->setContextProperty("flowRuntime", flowRuntime);
    engine.rootContext()->setContextProperty("widgetFactory", &widgetFactory);
    engine.rootContext()->setContextProperty("projectDocument", projectDocument);
    engine.rootContext()->setContextProperty("runtimeProjectDocument", projectDocument);
    
    // 设置QML导入路径
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));
    
    // 添加当前目录到导入路径
    const QString appDir = QCoreApplication::applicationDirPath();
    engine.addImportPath(appDir);
    engine.addImportPath(appDir + QStringLiteral("/qml"));
    engine.addImportPath(QDir(appDir).filePath(QStringLiteral("../qml")));
    // 连接引擎错误信号
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, &app, [&appendStartupLog](const QList<QQmlError> &warnings) {
        for (const QQmlError &warning : warnings) {
            appendStartupLog(QStringLiteral("qml warning: %1").arg(warning.toString()));
            qWarning() << "QML Warning:" << warning.toString();
        }
    });

    // 加载主QML文件（HyRuntimeApp.qml 内部管理 welcome/loading/running/error 状态机）
    const QUrl url(QStringLiteral("qrc:/runtime/qml/app/HyRuntimeApp.qml"));
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        appendStartupLog(QStringLiteral("engine root object empty"));
        qWarning() << "Failed to load QML file:" << url.toString();
        // 尝试加载独立错误页作为最后兜底
        const QUrl errorUrl(QStringLiteral("qrc:/runtime/qml/app/HyErrorPage.qml"));
        engine.load(errorUrl);
        if (engine.rootObjects().isEmpty()) {
            appendStartupLog(QStringLiteral("error page also failed to load"));
            qWarning() << "Failed to load error page QML:" << errorUrl.toString();
            return -1;
        }
        QObject *errorRoot = engine.rootObjects().constFirst();
        QWindow *errorWindow = qobject_cast<QWindow*>(errorRoot);
        if (errorWindow) {
            errorWindow->show();
            appendStartupLog(QStringLiteral("error page window shown"));
        }
        qInfo() << "Error page displayed, entering event loop";
    }

    // Ensure the window is visible
    QObject *rootObject = engine.rootObjects().constFirst();
    if (rootObject) {
        QWindow *window = qobject_cast<QWindow*>(rootObject);
        if (window) {
            window->show();
            appendStartupLog(QStringLiteral("runtime window shown"));
            qInfo() << "Runtime window shown successfully";
        } else {
            if (QMetaObject::invokeMethod(rootObject, "show")) {
                appendStartupLog(QStringLiteral("runtime root object shown via invokeMethod"));
                qInfo() << "Runtime window shown via show() method";
            } else {
                appendStartupLog(QStringLiteral("runtime root object missing show method"));
                qInfo() << "Runtime root object is not a window and has no show() method";
            }
        }
    }
    QObject::connect(&app, &QGuiApplication::lastWindowClosed, &app, [&appendStartupLog]() {
        appendStartupLog(QStringLiteral("runtime lastWindowClosed"));
    });
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &app, [&appendStartupLog]() {
        appendStartupLog(QStringLiteral("runtime aboutToQuit"));
    });
    
    qInfo() << "SCADA Runtime started successfully from" << url;
    return app.exec();
}
