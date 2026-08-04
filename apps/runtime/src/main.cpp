#include <QGuiApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QFile>
#include <QFileInfo>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QIcon>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QTimer>
#include <QTextStream>
#include <QProcess>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QtGui/QWindow>

#include "core/services/itagservice.h"
#include "core/services/mocktagservice.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/statictagservice.h"
#include "core/services/tagservicefactory.h"
#include "core/services/datasourcemanager.h"
#include "core/services/impl/bindingengine.h"
#include "uibridge/actionexecutor.h"
#include "uibridge/flowruntime.h"
#include "core/services/impl/alarmservice.h"
#include "core/services/impl/historyservice.h"
#include "core/project/projectdocument.h"
#include "core/project/projectfilereader.h"
#include "core/project/projecttagmodel.h"
#include "core/widgets/widgetfactory.h"
#include "core/metadata/componentmetadata.h"
#include "core/widgets/widgetmetaregistry.h"
#include "core/iec61499/IEC61499RuntimeManager.h"
#include "dashboard/MqttDataBridge.h"

// ── 组合根依赖（Issue #1187）──────────────────────────────────
// 同进程 ≠ 同边界：MQTT 会话属于 Adapter，Runtime 只装配、不持有协议客户端。
#include "messaging/bus/HyEmbeddedBus.h"
#if defined(HUAYAN_HAS_MQTT_ADAPTER)
#include "adapters/mqtt/HyPahoMqttAdapter.h"
#endif

#include <QMetaType>

#include <memory>

// IEC 61499 block registry — force linker to include static init
// IEC 61499 block registry — force-link to include static init
void forceLinkBlockRegistryInit();

/**
 * @file main.cpp
 * @brief Huayan SCADA ??????????????????
 * 
 * ???SCADA???????????????????????????
 * ?????????????????????????
 * ???????????
 * 
 * ????????HyRuntimeApp.qml ???????
 *   welcome  ?  loading  ?  running
 *                              ?
 *                           error
 */

// ── Forward declarations ───────────────────────────────────────
static int runDatasourceCli(int argc, char *argv[]);

int main(int argc, char *argv[])
{
    // ── --datasource headless CLI mode ────────────────────────
    // 必须在 QGuiApplication 之前检测，避免加载 QML 模块
    for (int i = 1; i < argc; ++i) {
        if (qstrcmp(argv[i], "--datasource") == 0) {
            return runDatasourceCli(argc, argv);
        }
    }

    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc, argv);
    const QString startupLogPath = QDir::temp().filePath(QStringLiteral("huayan-runtime-startup.log"));

    forceLinkBlockRegistryInit();
    auto appendStartupLog = [&startupLogPath](const QString &message) {
        QFile file(startupLogPath);
        if (file.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream stream(&file);
            stream << message << Qt::endl;
        }
    };
    QFile::remove(startupLogPath);
    appendStartupLog(QStringLiteral("runtime startup"));
    
    // ????????????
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
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("screenshot-path"),
        QStringLiteral("Save a screenshot of the window after loading, then exit."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("screenshot-show-diag"),
        QStringLiteral("Toggle F12 diagnostics panel before taking screenshot.")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("screenshot-delay-ms"),
        QStringLiteral("Milliseconds to wait before taking screenshot (default: 500)."),
        QStringLiteral("ms"),
        QStringLiteral("500")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("screenshot-page"),
        QStringLiteral("Page id or index to navigate to before taking screenshot."),
        QStringLiteral("page")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("record"),
        QStringLiteral("Record a screencast video of the running app (captures sequential frames, then ffmpeg stitch)."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("record-fps"),
        QStringLiteral("Frames per second (default: 2)."),
        QStringLiteral("fps"),
        QStringLiteral("2")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("record-duration"),
        QStringLiteral("Recording duration in seconds (default: 15)."),
        QStringLiteral("sec"),
        QStringLiteral("15")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("mqtt-broker"),
        QStringLiteral("MQTT broker URI consumed by the MQTT adapter."),
        QStringLiteral("uri"),
        QStringLiteral("tcp://localhost:1883")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("no-mqtt"),
        QStringLiteral("Do not start the MQTT adapter (runtime stays disconnected).")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("mock-data"),
        QStringLiteral("Explicitly enable the mock data source (never enabled automatically).")
    ));
    parser.process(app);
    
    // ????QML??
    QQmlApplicationEngine engine;

    // ADR-HY-001: JSON 资产作为单一真源，启动时加载并覆盖 C++ 内置组件注册
    ComponentMetadataRegistry::loadBuiltinAssetCatalog();
    WidgetMetaRegistry::loadBuiltinAssetCatalog();

    WidgetFactory widgetFactory(&app);

    QVariantMap projectDocument;
    ProjectDocument document;
    ProjectModel project;
    bool projectLoaded = false;
    QString projectPath;
    QString projectErrorMessage;
    if (parser.isSet(QStringLiteral("project"))) {
        projectPath = parser.value(QStringLiteral("project"));
        if (ProjectFileReader::readProjectDocument(projectPath, &document, &projectErrorMessage)) {
            projectLoaded = true;
            project = document.project;
            projectDocument = document.toVariantMap();
            qInfo() << "Loaded runtime project document from" << projectPath
                    << "with" << project.pages.size() << "page(s)";

            // IEC61499: load device model and initialize block execution engine (V0.2.3.0)
            auto *iec61499Mgr = new IEC61499RuntimeManager(&engine);
            if (iec61499Mgr->loadFromProject(document)) {
                iec61499Mgr->start();
                qInfo() << "IEC61499 Runtime Engine: device model loaded and started";
            } else {
                qInfo() << "IEC61499 Runtime Engine: project has no device model, skipping";
            }
            engine.rootContext()->setContextProperty("iec61499Manager", iec61499Mgr);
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

    // ── ??????????RuntimeDataBridge ──────────────────────
    auto *runtimeDataBridge = new RuntimeDataBridge(tagService, &app);

    // ── ??????????BindingEngine???????┐?)─────────────
    auto *bindingEngine = new BindingEngine(&app);
    bindingEngine->setDataBridge(runtimeDataBridge);

    // ── ??????????ActionExecutor???????┐?)────────────
    auto *actionExecutor = new ActionExecutor(&app);
    actionExecutor->setDataBridge(runtimeDataBridge);

    // ── ??????????FlowRuntime?????????┐?)─────────
    auto *flowRuntime = new FlowRuntime(bindingEngine, actionExecutor, runtimeDataBridge, &app);
    flowRuntime->initialize();

    // ── 创建并初始化 AlarmService（告警状态机）───-----------─
    auto *alarmService = new AlarmService(tagService, &app);

    // ── 从项目加载告警规则 ──────────────────────────────────
    if (projectLoaded && !project.alarmRules.isEmpty()) {
        alarmService->addAlarmRules(project.alarmRules);
        qInfo() << "AlarmService: loaded" << project.alarmRules.size()
                << "alarm rules from project";
    }

    // ── 组合根（Issue #1187）：Adapter → 受控总线 → Qt 投影 → QML ──
    //
    // 依赖方向：
    //   paho.mqtt.c → HyPahoMqttAdapter → hy_messaging 受控消息
    //               → MqttDataBridge（Qt 投影）→ QML
    //
    // 第一阶段允许同进程组合，但 MQTT 会话仍完全属于 Adapter：
    // QML 与 Qt 投影层都拿不到协议客户端对象。
    static Huayan::Messaging::HyEmbeddedBus runtimeBus;

    auto *mqttDataBridge = new huayan::dashboard::MqttDataBridge(&app);
    mqttDataBridge->attachRuntimeBus(&runtimeBus);
    mqttDataBridge->setBrokerUrl(parser.value(QStringLiteral("mqtt-broker")));

    // 数据流: 受控投影 → RuntimeDataBridge → ITagService → AlarmService
    QObject::connect(mqttDataBridge, &huayan::dashboard::MqttDataBridge::tagUpdated,
        [runtimeDataBridge](const QString &tagPath, double value, int /*quality*/, qint64 /*timestamp*/) {
            runtimeDataBridge->updateTagValue(tagPath, QVariant(value));
        });

#if defined(HUAYAN_HAS_MQTT_ADAPTER)
    static std::unique_ptr<Huayan::Adapters::Mqtt::HyPahoMqttAdapter> mqttAdapter;
    if (!parser.isSet(QStringLiteral("no-mqtt"))) {
        Huayan::Adapters::Mqtt::HyMqttAdapterConfig mqttConfig;
        mqttConfig.brokerUri = parser.value(QStringLiteral("mqtt-broker")).toStdString();
        mqttConfig.clientId = "huayan-runtime-dashboard";
        // 启动阶段不允许长时间阻塞 GUI 线程。首连失败即明确失败，
        // 运行端保持 disconnected/error，不静默成功、不自动切换 mock。
        mqttConfig.connectTimeoutMs = 1500;

        mqttAdapter = std::make_unique<Huayan::Adapters::Mqtt::HyPahoMqttAdapter>(
            &runtimeBus, mqttConfig);
        mqttDataBridge->setCommandPort(mqttAdapter.get());

        // Issue #1188：组合根显式声明主 MQTT 会话身份。
        // `connected` 只由该来源驱动；Modbus / OPC UA / mock /
        // "<source>/protocol" 报文诊断一律不得改变连接状态。
        mqttDataBridge->setPrimarySourceName(
            QString::fromStdString(mqttAdapter->primarySourceName()));

        std::string mqttError;
        if (!mqttAdapter->start(&mqttError)) {
            // 无 Broker 时明确失败：诊断面板保持 disconnected/error，
            // 绝不自动切换到模拟数据。
            qWarning().noquote()
                << "MQTT adapter failed to start:" << QString::fromStdString(mqttError);
        } else {
            qInfo().noquote() << "MQTT adapter connected to"
                              << parser.value(QStringLiteral("mqtt-broker"));
        }

        // Issue #1188 P0-3：退出顺序必须先断开写端口，再 stop/reset Adapter，
        // 避免 QML/信号在 Adapter 释放后继续解引用悬空 commandPort。
        // 顺序：setCommandPort(nullptr) → stop Adapter → reset Adapter → detach bus。
        QObject::connect(&app, &QCoreApplication::aboutToQuit, &app, [mqttDataBridge]() {
            if (mqttAdapter) {
                mqttDataBridge->setCommandPort(nullptr);
                mqttAdapter->stop();
                mqttAdapter.reset();
            }
            mqttDataBridge->detachRuntimeBus();
        });
    } else {
        qInfo() << "MQTT adapter disabled by --no-mqtt";
    }
#else
    qWarning() << "Runtime built without MQTT adapter (HUAYAN_BUILD_MQTT=OFF)";
#endif

    // 模拟数据源只能显式启用；生产默认关闭，不因连接失败而自动进入。
    const bool mockDataRequested =
        parser.isSet(QStringLiteral("mock-data"))
        || qEnvironmentVariableIntValue("HUAYAN_RUNTIME_MOCK_DATA") == 1;
    if (mockDataRequested) {
        mqttDataBridge->setMockEnabled(true);
        qInfo() << "Mock data source enabled explicitly by startup option";
    }

    // ── 创建并初始化 HistoryService（趋势/历史数据采样 + 文件持久化）───
    auto *trendService = new HistoryService(tagService, &app);
    if (!projectPath.isEmpty()) {
        const QString projectDir = QFileInfo(projectPath).absolutePath();
        trendService->setProjectDir(projectDir);
    }

    qInfo() << "Core services initialized:"
            << "RuntimeDataBridge =" << runtimeDataBridge
            << "BindingEngine =" << bindingEngine
            << "ActionExecutor =" << actionExecutor
            << "FlowRuntime =" << flowRuntime
            << "AlarmService =" << alarmService
            << "MqttDataBridge =" << mqttDataBridge
            << "HistoryService =" << trendService;

    // ── 注册告警类型元数据（QML 访问 AlarmEvent/AlarmRule）───
    qRegisterMetaType<AlarmEvent>("AlarmEvent");
    qRegisterMetaType<AlarmRule>("AlarmRule");
    qRegisterMetaType<QList<AlarmEvent>>("QList<AlarmEvent>");
    qRegisterMetaType<QList<AlarmRule>>("QList<AlarmRule>");

    engine.rootContext()->setContextProperty("tagManager", tagService);
    engine.rootContext()->setContextProperty("runtimeDataBridge", runtimeDataBridge);
    engine.rootContext()->setContextProperty("bindingEngine", bindingEngine);
    engine.rootContext()->setContextProperty("actionExecutor", actionExecutor);
    engine.rootContext()->setContextProperty("flowRuntime", flowRuntime);
    engine.rootContext()->setContextProperty("alarmService", alarmService);
    engine.rootContext()->setContextProperty("mqttDataBridge", mqttDataBridge);
    engine.rootContext()->setContextProperty("trendService", trendService);
    engine.rootContext()->setContextProperty("widgetFactory", &widgetFactory);
    engine.rootContext()->setContextProperty("projectDocument", projectDocument);
    engine.rootContext()->setContextProperty("runtimeProjectDocument", projectDocument);
    
    // ????QML???·?
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));
    
    // ??????????·?
    const QString appDir = QCoreApplication::applicationDirPath();
    engine.addImportPath(appDir);
    engine.addImportPath(appDir + QStringLiteral("/qml"));
    engine.addImportPath(QDir(appDir).filePath(QStringLiteral("../qml")));
    // ?????????
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, &app, [&appendStartupLog](const QList<QQmlError> &warnings) {
        for (const QQmlError &warning : warnings) {
            appendStartupLog(QStringLiteral("qml warning: %1").arg(warning.toString()));
            qWarning() << "QML Warning:" << warning.toString();
        }
    });

    // ?????????HyRuntimeApp.qml ??????????t?welcome/loading/running/error ?????D??)?
    const QUrl url(QStringLiteral("qrc:/runtime/qml/app/HyRuntimeApp.qml"));
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        appendStartupLog(QStringLiteral("engine root object empty"));
        qWarning() << "Failed to load QML file:" << url.toString();
        // ???????????????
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
    const QString screenshotPath = parser.value(QStringLiteral("screenshot-path"));
    if (rootObject) {
        QWindow *window = qobject_cast<QWindow*>(rootObject);
        if (window) {
            window->show();
            appendStartupLog(QStringLiteral("runtime window shown"));
            qInfo() << "Runtime window shown successfully";

            if (!screenshotPath.isEmpty()) {
                QQuickWindow *qw = qobject_cast<QQuickWindow*>(window);
                if (qw) {
                    int delayMs = parser.value(QStringLiteral("screenshot-delay-ms")).toInt();
                    if (delayMs < 100) delayMs = 100;
                    const bool showDiag = parser.isSet(QStringLiteral("screenshot-show-diag"));
                    if (showDiag) {
                        // Find the runtime window child that has diagnosticsVisible property
                        QObject *runtimeWin = nullptr;
                        const auto children = rootObject->children();
                        for (QObject *child : children) {
                            if (child->property("diagnosticsVisible").isValid()) {
                                runtimeWin = child;
                                break;
                            }
                        }
                        if (runtimeWin) {
                            runtimeWin->setProperty("diagnosticsVisible", true);
                            qInfo() << "Diagnostics panel toggled on via property set";
                        } else {
                            qWarning() << "Could not find runtimeWindow for diagnostics toggle";
                        }
                    }
                    const QString screenshotPage = parser.value(QStringLiteral("screenshot-page"));
                    if (!screenshotPage.isEmpty()) {
                        qInfo() << "Page navigation requested:" << screenshotPage;
                    }
                    auto captureFunc = [qw, screenshotPath, &app]() {
                        auto grabResult = qw->contentItem()->grabToImage();
                        if (grabResult) {
                            QObject::connect(grabResult.data(), &QQuickItemGrabResult::ready,
                                [grabResult, screenshotPath, &app]() {
                                    grabResult->image().save(screenshotPath);
                                    qInfo() << "Screenshot saved to" << screenshotPath;
                                    app.quit();
                                });
                        } else {
                            qWarning() << "Failed to grab window content";
                            app.quit();
                        }
                    };
                    qInfo() << "Screenshot will be taken after" << delayMs << "ms delay";
                    if (!screenshotPage.isEmpty()) {
                        QTimer::singleShot(delayMs, [qw, screenshotPath, screenshotPage, rootObject, captureFunc]() {
                            QObject *scene = rootObject->findChild<QObject*>(QStringLiteral("runtimeScene"));
                            if (scene) {
                                QMetaObject::invokeMethod(scene, "selectPage",
                                    Q_ARG(QVariant, QVariant(screenshotPage)));
                                qInfo() << "Page navigated, capturing after 500ms settle";
                                QTimer::singleShot(500, captureFunc);
                            } else {
                                qWarning() << "Could not find runtimeScene for page navigation";
                                captureFunc();
                            }
                        });
                    } else {
                        QTimer::singleShot(delayMs, captureFunc);
                    }
                } else {
                    qWarning() << "Root object is not a QQuickWindow, cannot take screenshot";
                }
            }

            // Recording mode — inside if(window), after screenshot path handling
            const QString recordPath = parser.value(QStringLiteral("record"));
            if (!recordPath.isEmpty()) {
                QQuickWindow *qw = qobject_cast<QQuickWindow*>(window);
                if (!qw) {
                    qWarning() << "Cannot record: root object is not a QQuickWindow";
                } else {
                    int fps = parser.value(QStringLiteral("record-fps")).toInt();
                    if (fps < 1) fps = 1;
                    if (fps > 10) fps = 10;
                    int durationSec = parser.value(QStringLiteral("record-duration")).toInt();
                    if (durationSec < 3) durationSec = 3;
                    if (durationSec > 60) durationSec = 60;
                    int totalFrames = fps * durationSec;
                    int intervalMs = 1000 / fps;
                    const QString absRecordPath = QFileInfo(recordPath).absoluteFilePath();
                    const QString frameDir = QDir::temp().filePath(
                        QStringLiteral("huayan_record_%1").arg(QCoreApplication::applicationPid()));
                    QDir().mkpath(frameDir);
                    qInfo() << "Recording:" << absRecordPath
                            << totalFrames << "frames at" << fps << "fps"
                            << "frames in" << frameDir;

                    struct SceneAction { int frame; QString page; bool toggleDiagOn; bool toggleDiagOff; };
                    QVector<SceneAction> scenes;
                    scenes.append({0, QString(), false, false});
                    int fiveSec = 5 * fps;
                    int halfWay = totalFrames / 2;
                    scenes.append({fiveSec, QString(), true, false});
                    scenes.append({fiveSec + fps, QString(), false, true});
                    scenes.append({halfWay, QStringLiteral("1"), false, false});
                    scenes.append({halfWay + 3*fps, QStringLiteral("0"), false, false});

                    auto *recordTimer = new QTimer(&app);
                    int *currentFrame = new int(0);
                    QObject::connect(recordTimer, &QTimer::timeout,
                        [qw, frameDir, absRecordPath, &app, currentFrame, totalFrames, fps,
                         intervalMs, scenes, rootObject, recordTimer]() {

                        if (*currentFrame >= totalFrames) {
                            qInfo() << "Recording complete. Stitching" << totalFrames << "frames...";
                            recordTimer->stop();
                            QProcess *ffmpeg = new QProcess();
                            ffmpeg->setWorkingDirectory(frameDir);
                            QObject::connect(ffmpeg, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                                [ffmpeg, frameDir, absRecordPath, &app](int exitCode, QProcess::ExitStatus) {
                                if (exitCode == 0) {
                                    qInfo() << "Video saved to" << absRecordPath;
                                } else {
                                    qWarning() << "ffmpeg failed:" << ffmpeg->readAllStandardError();
                                }
                                QDir(frameDir).removeRecursively();
                                app.quit();
                            });
                            ffmpeg->start(QStringLiteral("ffmpeg"), {
                                QStringLiteral("-y"),
                                QStringLiteral("-framerate"), QString::number(fps),
                                QStringLiteral("-i"), QStringLiteral("frame_%05d.png"),
                                QStringLiteral("-c:v"), QStringLiteral("libx264"),
                                QStringLiteral("-pix_fmt"), QStringLiteral("yuv420p"),
                                QStringLiteral("-preset"), QStringLiteral("fast"),
                                absRecordPath
                            });
                            return;
                        }

                        for (const auto &scene : scenes) {
                            if (scene.frame == *currentFrame) {
                                if (!scene.page.isEmpty()) {
                                    QObject *sceneObj = rootObject->findChild<QObject*>(
                                        QStringLiteral("runtimeScene"));
                                    if (sceneObj) {
                                        QMetaObject::invokeMethod(sceneObj, "selectPage",
                                            Q_ARG(QVariant, QVariant(scene.page)));
                                    }
                                }
                                if (scene.toggleDiagOn) {
                                    const auto children = rootObject->children();
                                    for (QObject *child : children) {
                                        if (child->property("diagnosticsVisible").isValid()) {
                                            child->setProperty("diagnosticsVisible", true);
                                            qInfo() << "Diagnostics ON at frame" << *currentFrame;
                                            break;
                                        }
                                    }
                                }
                                if (scene.toggleDiagOff) {
                                    const auto children = rootObject->children();
                                    for (QObject *child : children) {
                                        if (child->property("diagnosticsVisible").isValid()) {
                                            child->setProperty("diagnosticsVisible", false);
                                            qInfo() << "Diagnostics OFF at frame" << *currentFrame;
                                            break;
                                        }
                                    }
                                }
                            }
                        }

                        auto grabResult = qw->contentItem()->grabToImage();
                        if (grabResult) {
                            QString framePath = QStringLiteral("%1/frame_%2.png")
                                .arg(frameDir)
                                .arg(*currentFrame + 1, 5, 10, QChar('0'));
                            QObject::connect(grabResult.data(), &QQuickItemGrabResult::ready,
                                [grabResult, framePath]() {
                                    grabResult->image().save(framePath);
                                });
                        }
                        if ((*currentFrame) % (fps * 2) == 0) {
                            qInfo() << "Recording frame" << (*currentFrame + 1) << "/" << totalFrames;
                        }
                        (*currentFrame)++;
                    });
                    recordTimer->start(intervalMs);
                }
            }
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

// ── --datasource headless CLI mode ──────────────────────────────

static int runDatasourceCli(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("Huayan SCADA Datasource CLI");
    app.setApplicationVersion(QStringLiteral("V1.0.0.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Huayan SCADA --datasource headless mode"));
    parser.addHelpOption();
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("p") << QStringLiteral("project"),
        QStringLiteral("Load a Huayan project JSON file."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("i") << QStringLiteral("interval"),
        QStringLiteral("Print interval in milliseconds (default: 1000)."),
        QStringLiteral("ms"),
        QStringLiteral("1000")
    ));
    // Strip --datasource from args before parsing (it's consumed by main())
    QStringList cliArgs = app.arguments();
    cliArgs.removeAll(QStringLiteral("--datasource"));
    parser.process(cliArgs);

    const QString projectPath = parser.value(QStringLiteral("project"));
    if (projectPath.isEmpty()) {
        qCritical().noquote() << "Error: --project / -p is required";
        parser.showHelp(1);
        return 1;
    }

    // Load project
    ProjectModel project;
    QString error;
    if (!ProjectFileReader::readProject(projectPath, &project, &error)) {
        qCritical().noquote() << "Failed to load project:" << error;
        return 1;
    }

    if (project.dataSources.isEmpty()) {
        qWarning().noquote() << "No data sources found in project — nothing to do.";
        return 0;
    }

    // Create tag service (use static backend for tag metadata)
    QString tagError;
    ITagService *tagService = TagServiceFactory::create(
        QStringLiteral("static"), QString(), &app, &tagError);
    if (!tagService) {
        qCritical().noquote() << "Failed to create tag service:" << tagError;
        return 1;
    }

    // Create bridge and DataSourceManager
    auto *bridge = new RuntimeDataBridge(tagService, &app);
    auto *dsManager = new DataSourceManager(bridge, &app);

    if (!dsManager->loadFromNodes(project.dataSources)) {
        qCritical().noquote() << "Failed to load data sources from project";
        return 1;
    }

    qInfo().noquote() << "Loaded" << project.dataSources.size() << "data source(s). Starting...";

    // Start all adapters
    dsManager->startAll();

    // Periodic print timer
    const int intervalMs = parser.value(QStringLiteral("interval")).toInt();
    QTimer printTimer;
    printTimer.setInterval(intervalMs);
    QObject::connect(&printTimer, &QTimer::timeout, [bridge]() {
        QVariantMap snapshot = bridge->snapshot();
        QJsonObject root;
        for (auto it = snapshot.constBegin(); it != snapshot.constEnd(); ++it) {
            const QVariantMap &info = it.value().toMap();
            QJsonObject entry;
            entry[QStringLiteral("value")] = QJsonValue::fromVariant(info.value(QStringLiteral("value")));
            entry[QStringLiteral("quality")] = info.value(QStringLiteral("quality"), 0).toInt();
            root[it.key()] = entry;
        }
        QTextStream(stdout) << QJsonDocument(root).toJson(QJsonDocument::Compact) << Qt::endl;
    });

    // Graceful shutdown
    QObject::connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, [dsManager]() {
        dsManager->stopAll();
        qInfo().noquote() << "Datasource CLI: all adapters stopped.";
    });

    qInfo().noquote() << "Datasource CLI running. Press Ctrl+C to stop.";
    printTimer.start();
    return app.exec();
}
