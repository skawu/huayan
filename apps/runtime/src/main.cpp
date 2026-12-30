#include <QGuiApplication>
#include <QStandardPaths>
#include <QQuickStyle>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QFile>
#include <QFileInfo>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QQmlContext>
#include <QIcon>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QImage>
#include <memory>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QTimer>
#include <QTextStream>
#include <QProcess>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QRegularExpression>
#include <QCryptographicHash>
#include <QtGui/QWindow>
#include <QFontDatabase>
#include <QFont>
#include <cstdio>

#include "core/services/itagservice.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/MockTagStore.h"
#include "huayan/runtime/session/RuntimeSession.h"
#include "core/services/datasourcemanager.h"
#include "core/services/impl/bindingengine.h"
#include "uibridge/actionexecutor.h"
#include "uibridge/flowruntime.h"
#include "core/services/impl/alarmservice.h"
#include "core/services/impl/historyservice.h"
// #2836 D89（最小真实接线）：趋势端口外观 + 运行监控端口实现（MonitorRepository / MonitorTrendService）
#include "trend/TrendServiceFacade.h"
#include "MonitorRepository.h"
#include "MonitorTrendService.h"
// #2836 D91-a=A（告警混合最小接线）：端口外观 + 端口适配器（包既有 AlarmService ⇒ 同源）
#include "alarm/AlarmServiceFacade.h"
#include "alarm/LegacyAlarmPortAdapter.h"
#include "core/diagnostics/startup_diagnostics.h"
// #983：Runtime 生产加载链只消费 canonical ProjectDocument（经唯一加载入口），
// 不再持有 `ProjectFileReader`（历史 Qt/legacy reader）作为 Authority。
#include "project/runtimecanonicalload.h"
#include "project/runtimeprojectview.h"
#include "project/runtimeprojectloader.h"
#include "project/AdmittedPackageRuntime.h"
// G2: reused Draft (#2966) durable activation store + candidate builder, compiled into
// the single native boundary. Persists active packageId/digest/profile across restarts.
#include "runtime_native/RuntimeActivation.h"
#include "runtime_native/RuntimePackageRetention.h"
#include "runtime_native/RuntimeStoreLock.h"
// #2917 S0 Trial Bundle：把确定性监测引擎暴露给 Trial Bundle UI。
#include "project/S0TrialBundleQmlBridge.h"
#include <QTemporaryFile>
#include <QEventLoop>
#include <cmath>
#include "huayan/infrastructure/engineering/CanonicalProjectReader.h"
#include "core/widgets/widgetfactory.h"
#include "core/metadata/componentmetadata.h"
#include "core/widgets/widgetmetaregistry.h"
#include "core/iec61499/IEC61499RuntimeManager.h"
#include "dashboard/MqttDataBridge.h"
// #1187: concrete MQTT session boundary (owns paho.mqtt.c; not visible to QML).
#include "mqtt-bridge/hy_mqtt_runtime_adapter.h"
// #2966 / B2: resolve an authorized EnvironmentBindingSet before activating a broker
// connection (replaces the built-in TEST-only selection with real, signed authorization).
#include "runtime_native/EnvironmentBindingResolver.h"
#include "huayan/runtime/messaging/MqttEndpointQualification.h"
// B1 (P0-G): which release-authority PUBLIC trust root this binary embedded.
#include "runtime_native/ReleaseAuthorityCrypto.h"
// #4 国际化：I18nManager 接线为 QML 上下文属性 `i18n`。
#include "I18nManager.h"

#include <QMetaType>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <variant>
#include <vector>

// IEC 61499 block registry — force linker to include static init
// IEC 61499 block registry — force-link to include static init
void forceLinkBlockRegistryInit();

/**
 * @file main.cpp
 * @brief Huayan Runtime 进程入口（GUI 运行态与 --datasource 无头模式）。
 *
 * 装配应用身份与产品版本（HUAYAN_PRODUCT_VERSION）、加载 canonical 工程文档、
 * 建立消息端口与数据桥接（样本经 RuntimeDataBridge::applySample 保真落入唯一
 * 权威 ITagService），并装入 QML 运行壳；无头模式提供数据源 CLI。
 *
 * 注：本注释原先的中文描述因历史编码事故退化为字面问号（#2825 ③），此处重写。
 * 
 * 运行壳页面状态：welcome -> loading -> running。
 *                           error
 */

// ── Forward declarations ───────────────────────────────────────
static int runDatasourceCli(int argc, char *argv[]);

/// #983：QString 路径 → std::filesystem::path（Windows 走 UTF-16，POSIX 走 UTF-8），
/// 保证含空格/非 ASCII 的工程路径在 canonical 读缝上无损往返。
static std::filesystem::path filesystemPathFromQString(const QString &path)
{
#ifdef Q_OS_WIN
    return std::filesystem::path(path.toStdWString());
#else
    return std::filesystem::path(path.toUtf8().constData());
#endif
}

static QString qStringFromFilesystemPath(const std::filesystem::path &path)
{
#ifdef Q_OS_WIN
    return QString::fromStdWString(path.wstring());
#else
    return QString::fromUtf8(path.string().c_str());
#endif
}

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
    // The Runtime's branded industrial controls customize backgrounds,
    // indicators and content. The Windows native Qt Quick Controls style
    // does not support those overrides consistently. Qt recommends Basic
    // for customized controls; set it before loading ANY Controls QML.
    // Preserve an explicit environment override for compatibility testing.
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
        QQuickStyle::setStyle(QStringLiteral("Basic"));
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
    installStartupCrashDiagnostics(startupLogPath);

    // #3102 视觉证据：offscreen 平台在 Windows 上不会自动回退到系统 CJK 字体，
    // 导致真实 Runtime 帧中文是方框。仅在证据模式装载 Microsoft YaHei。
    if (QGuiApplication::platformName().startsWith(QStringLiteral("offscreen"))) {
        const QString cjkFont = QDir::toNativeSeparators(
            QDir::rootPath() + QStringLiteral("/Windows/Fonts/msyh.ttc"));
        const int fontId = QFontDatabase::addApplicationFont(cjkFont);
        const QStringList families = QFontDatabase::applicationFontFamilies(fontId);
        if (!families.isEmpty()) {
            QFont uiFont = app.font();
            uiFont.setFamily(families.first());
            app.setFont(uiFont);
            appendStartupLog(QStringLiteral("offscreen CJK font loaded: ") + families.first());
        } else {
            appendStartupLog(QStringLiteral("offscreen CJK font load FAILED: ") + cjkFont);
        }
    }

    // ── B1 (P0-G): release-authority trust-root identity ──────────────────
    // A package is only admitted if its signatures verify against the PUBLIC
    // anchors compiled into THIS binary. State the domain so operators can tell a
    // production build from an isolated test build, and make the DEV trust root
    // refuse to masquerade as production when the deployment demands otherwise.
    {
        using namespace huayan::infrastructure::runtime;
        const QString trustDomain = QString::fromLatin1(kReleaseTrustDomainName());
        const bool productionTrust = isProductionTrustDomain();
        const QString releaseFp =
            QString::fromStdString(publicAnchorFingerprint(kReleaseAuthorityPublicKeyPem())).left(16);
        qInfo().noquote() << "[trust] domain=" << trustDomain
                          << "releaseAnchorSha256=" << releaseFp;
        appendStartupLog(QStringLiteral("release trust domain=%1 releaseAnchorSha256=%2")
                             .arg(trustDomain, releaseFp));
        if (qEnvironmentVariableIsSet("HUAYAN_REQUIRE_PRODUCTION_TRUST")
            && qEnvironmentVariableIntValue("HUAYAN_REQUIRE_PRODUCTION_TRUST") == 1
            && !productionTrust) {
            qCritical().noquote()
                << "[trust] refusing to run: HUAYAN_REQUIRE_PRODUCTION_TRUST=1 but this "
                   "binary embeds the DEV release trust root (domain=DEV). Rebuild with "
                   "-DHUAYAN_RELEASE_TRUST_DOMAIN=PRODUCTION and provisioned public anchors.";
            appendStartupLog(QStringLiteral("refused: production trust required but DEV anchors embedded"));
            return 3;
        }
    }

    // 应用身份：名称 / 版本 / 组织（#2291 身份收敛）
    app.setApplicationName("Huayan Runtime");
    app.setApplicationVersion(QStringLiteral(HUAYAN_PRODUCT_VERSION));
    app.setOrganizationName("Huayan Software");

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Huayan Runtime"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("project"),
        QStringLiteral("Load a Huayan project JSON file."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("package"),
        QStringLiteral("Load a packaged RuntimePackage artifact (JSON with modelBundleJson = frozen canonical project document). "
                      "Consumed through the same canonical ingestion chain as --project (real tag/alarm/datasource ingestion, fail-closed)."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("package-dir"),
        QStringLiteral("Admit a formal RuntimePackage DIRECTORY (manifest.json + runtime-snapshot.json + resources) "
                      "through the native #2966 admission. Raw .hy / S0 / legacy inputs are rejected (fail-closed). "
                      "Tag types come from resources/tag-catalog.json."),
        QStringLiteral("dir")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("runtime-store"),
        QStringLiteral("Stable durable runtime store root (retained signed packages + "
                      "activation-state.json). Defaults to the application data location; "
                      "pass the SAME root after restarts or when the distribution moves."),
        QStringLiteral("dir"),
        QStringLiteral("")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("rollback"),
        QStringLiteral("Explicitly re-admit and activate the previously selected retained "
                      "package. Requires --runtime-store state with a previous identity.")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("recover-stored"),
        QStringLiteral("Restart from the retained ACTIVE package in --runtime-store without "
                      "the original distribution directory. Re-admits the retained bytes.")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("switch"),
        QStringLiteral("Explicitly commit a new selection for --package-dir even when its "
                      "identity matches ACTIVE (e.g. a changed environment binding revision). "
                      "Ordinary restarts must omit this flag.")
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
        QStringList() << QStringLiteral("screenshot-live-tag"),
        QStringLiteral("LIVE GUI evidence only: wait for an authorized, connected formal "
                       "package to receive a fresh MQTT sample for this canonical tag "
                       "before the screenshot. Never a mock/preview proof."),
        QStringLiteral("tag")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("screenshot-live-value"),
        QStringLiteral("Expected live MQTT tag value; required with --screenshot-live-tag."),
        QStringLiteral("value")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("screenshot-live-timeout-ms"),
        QStringLiteral("Maximum time to wait for confirmed MQTT subscription/sample "
                       "before failing the screenshot (default 15000ms)."),
        QStringLiteral("ms"), QStringLiteral("15000")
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
        QStringList() << QStringLiteral("broker"),
        QStringLiteral("MQTT broker URI to auto-connect on startup (e.g. tcp://localhost:1883). "
                      "Enables the real-data vertical without a manual connect click. "
                      "Requires an authorized environment binding set (--binding-set); absent "
                      "bindings fail-closed instead of starting an unauthorized connection."),
        QStringLiteral("uri")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("binding-set"),
        QStringLiteral("Path to an authorized EnvironmentBindingSet JSON. When --broker is set, the "
                      "admitted package's environment requirements are resolved against this set via "
                      "the #2966 EnvironmentBindingResolver; resolution failure fails closed."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("runtime-profile"),
        QStringLiteral("Expected runtime profile id that the --binding-set must declare."),
        QStringLiteral("id")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("allow-test-active"),
        QStringLiteral("DEV ONLY: authorize --broker activation with the built-in TEST binding set "
                      "(bindingSetId=test). Never use for a site-authorized connection; clearly "
                      "marked and rejected unless explicitly opted in.")));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("package-selftest"),
        QStringLiteral("Headless process-level self-check: admit --package-dir, connect --broker, "
                      "wait for --expect-tag/--expect-value, print SELFTEST PASS|FAIL, exit 0|1. "
                      "No window is created.")));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("expect-tag"),
        QStringLiteral("Tag path(s) expected by --package-selftest; comma-separated for "
                       "independent channels (e.g. pressure,flow_rate)."), QStringLiteral("tag")));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("expect-value"),
        QStringLiteral("Value(s) expected by --package-selftest; comma-separated and paired "
                       "with --expect-tag."), QStringLiteral("value")));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("selftest-timeout-ms"),
        QStringLiteral("--package-selftest timeout in milliseconds."), QStringLiteral("ms"),
        QStringLiteral("15000")));
    parser.process(app);

    // Reject ambiguous launch intent before opening a project or mutating
    // the durable runtime store. --switch only modifies --package-dir.
    const bool formalDir = parser.isSet(QStringLiteral("package-dir"));
    const int selectionCount = static_cast<int>(parser.isSet(QStringLiteral("project")))
        + static_cast<int>(parser.isSet(QStringLiteral("package")))
        + static_cast<int>(formalDir)
        + static_cast<int>(parser.isSet(QStringLiteral("rollback")))
        + static_cast<int>(parser.isSet(QStringLiteral("recover-stored")));
    if (selectionCount > 1
        || (parser.isSet(QStringLiteral("switch")) && !formalDir)) {
        std::fputs("RUNTIME_SELECTION_CONFLICT: choose one project/package/recovery entry;"
                   " --switch requires --package-dir\n", stderr);
        return 2;
    }
    
    // Reject an invalid or unsupported requested security mode before reading/
    // mutating activation state or accepting any broker configuration.
    const auto requestedBroker = parser.value(QStringLiteral("broker"));
    if (!requestedBroker.isEmpty()) {
        using namespace huayan::runtime::messaging;
        const auto eligibility = qualifyMqttEndpoint(requestedBroker.toStdString());
        if (eligibility != MqttEndpointQualification::PlainSupported) {
            std::fprintf(stderr, "MQTT connection rejected: %s\n",
                         mqttEndpointQualificationCode(eligibility));
            return 2;
        }
    }

    // Explicit activation-changing commands must not silently degrade to an
    // inactive candidate preview. Reject before touching the durable store.
    if ((parser.isSet(QStringLiteral("rollback"))
         || parser.isSet(QStringLiteral("switch")))
        && parser.value(QStringLiteral("broker")).trimmed().isEmpty()) {
        std::fputs("RUNTIME_ACTIVATION_REQUIRED: --rollback and --switch require an authorized broker\n", stderr);
        return 2;
    }

    // ????QML??
    QQmlApplicationEngine engine;

    // #4 国际化：将 I18nManager 接线为 QML 上下文属性 `i18n`。
    // 翻译 JSON 由 HuayanI18n 的 install 规则落到 <prefix>/share/huayan/i18n。
    // 任意绑定需用 i18n.translate(key) 且引用 i18n.translationVersion 以在切换语言时重译。
    auto &i18n = huayan::I18nManager::instance();
    i18n.setBaseDir(QDir(QCoreApplication::applicationDirPath())
                        .filePath(QStringLiteral("../share/huayan/i18n")));
    i18n.loadLanguage(QStringLiteral("zh-CN"));
    engine.rootContext()->setContextProperty(QStringLiteral("i18n"), &i18n);

    // #2917 S0 Trial Bundle：注册监测引擎 QML 类型，供 Trial Bundle 页面消费。
    qmlRegisterType<huayan::runtime::s0::S0TrialBundleQmlBridge>(
        "Huayan.Runtime.S0", 1, 0, "S0TrialBundleBridge");

    // ADR-HY-001: JSON 资产作为单一真源，启动时加载并覆盖 C++ 内置组件注册
    ComponentMetadataRegistry::loadBuiltinAssetCatalog();
    WidgetMetaRegistry::loadBuiltinAssetCatalog();

    WidgetFactory widgetFactory(&app);

    // #983：Runtime 工程 Authority = committed canonical ProjectDocument（唯一加载入口）。
    //         下游 Qt/QVariant 表示只是派生视图，绝不构成第二持久化根，且不存在
    //         legacy fallback（legacy/未迁移输入一律 fail-closed 为 migration-required）。
    QVariantMap projectDocument;
    bool projectLoaded = false;
    huayan::domain::engineering::ProjectDocument canonicalProject;
    QString projectPath;
    QString projectLoadState = QStringLiteral("no-project-requested");
    QString projectLoadMessage;
    QString projectLoadDetail;
    // P0-E3: state for the formal directory-package entry (--package-dir).
    bool packageAdmitted = false;
    QString admittedPackageDir;
    huayan::runtime::package::AdmittedPackageInfo admittedPackage;
    // WP05: one stable store root, guarded by one live writer. Selection changes are
    // explicit; an ordinary restart only re-admits the already selected retained bytes.
    namespace rt = huayan::infrastructure::runtime;
    enum class FormalSelectionMode { None, Recovered, FirstEnable, Switch, Rollback };
    FormalSelectionMode formalSelection = FormalSelectionMode::None;
    std::optional<rt::RuntimeStoreLock> runtimeStoreLock;
    std::optional<rt::RuntimeActivationStore> activationStore;
    std::optional<rt::RuntimePackageRetention> packageRetention;

    // #1177 纵向贯通（正式 RuntimePackage 接纳）：封装 canonical 文档摄取，
    // --project 与 --package 共用同一真实摄取链（标签/告警/数据源/MQTT），fail-closed。
    const auto ingestCanonical = [&](const std::filesystem::path &path, const QString &label) -> bool {
        const auto load = huayan::runtime::loadRuntimeProjectFromCanonicalPath(path);
        for (const std::string &line : huayan::runtime::runtimeProjectLoadLogLines(load)) {
            const QString text = QString::fromStdString(line);
            qInfo().noquote() << text;
            appendStartupLog(text);
        }
        projectLoadState = QString::fromUtf8(
            huayan::runtime::runtimeProjectLoadStateToken(load.state));
        projectLoadMessage = QString::fromUtf8(
            huayan::runtime::runtimeProjectPrimaryMessage(load.state));
        projectLoadDetail = QString::fromStdString(load.detail);
        if (!load.ok()) {
            // fail-closed：不加载、不预览、不回落 legacy。
            qWarning().noquote()
                << QStringLiteral("Runtime project load failed (%1): state=%2 detail=%3")
                       .arg(label, projectLoadState, projectLoadDetail);
            return false;
        }
        projectLoaded = true;
        canonicalProject = load.document;
        projectDocument = huayan::runtime::runtimeProjectView(load.document);
        projectPath = qStringFromFilesystemPath(path);
        qInfo().noquote()
            << QStringLiteral("Loaded canonical project document (%1) with %2 page(s)")
                   .arg(label)
                   .arg(huayan::infrastructure::engineering::extractPageCount(load.document));
        return true;
    };

    if (parser.isSet(QStringLiteral("project"))) {
        // A raw canonical .hy is a DEV preview input, not a released RuntimePackage.
        // PRODUCTION must use the native --package-dir admission boundary.
        if (huayan::infrastructure::runtime::isProductionTrustDomain()) {
            qCritical().noquote()
                << QStringLiteral("--project is DEV preview only; PRODUCTION must use "
                                  "--package-dir native signed admission");
            return 3;
        }
        const QString p = parser.value(QStringLiteral("project"));
        if (ingestCanonical(filesystemPathFromQString(p), QStringLiteral("project=") + p)) {
            // IEC61499：canonical 工程不携带 device model（#960 矩阵中非空 deviceModel
            // 无授权 canonical 落点），RuntimeSession 装配属后续任务，故此处只提供管理器。
            auto *iec61499Mgr = new IEC61499RuntimeManager(&engine);
            qInfo() << "IEC61499 Runtime Engine: canonical project carries no device model, "
                       "assembly is out of scope for this load chain";
            engine.rootContext()->setContextProperty("iec61499Manager", iec61499Mgr);
        }
    } else if (parser.isSet(QStringLiteral("package"))) {
        // #3102 R01：--package 是 DEV 兼容预览入口，不是正式签名接纳。
        // 生产信任域二进制必须走 --package-dir 的原生 Admission，不能由此绕过。
        if (huayan::infrastructure::runtime::isProductionTrustDomain()) {
            qCritical().noquote()
                << QStringLiteral("--package is a DEV compatibility preview only; a PRODUCTION "
                                  "trust-domain binary must use --package-dir native admission");
            return 3;
        }
        // 读取兼容 JSON，抽取 modelBundleJson（冻结的 canonical 工程文档），
        // 经同一 canonical 摄取链消费（fail-closed）。
        const QString pkgPath = parser.value(QStringLiteral("package"));
        QFile pkgFile(pkgPath);
        if (!pkgFile.open(QIODevice::ReadOnly)) {
            qCritical().noquote() << QStringLiteral("Cannot open package file: ") << pkgPath;
            return 1;
        }
        const QJsonDocument pkgDoc = QJsonDocument::fromJson(pkgFile.readAll());
        if (pkgDoc.isNull() || !pkgDoc.isObject()) {
            qCritical().noquote() << QStringLiteral("Invalid package JSON: ") << pkgPath;
            return 1;
        }
        const QJsonObject pkg = pkgDoc.object();
        const QString modelBundleJson = pkg.value(QStringLiteral("modelBundleJson")).toString();
        if (modelBundleJson.isEmpty()) {
            qCritical().noquote() << QStringLiteral("Package has no modelBundleJson: ") << pkgPath;
            return 1;
        }
        // #3102 R01 内容完整性校验（fail-closed）：兼容预览也必须声明 64 位十六进制
        // SHA-256。缺失、格式错误或与 modelBundleJson 不一致一律拒绝；
        // 此入口不做签名验签，绝不冒充正式 AdmittedPackage。
        const QString declaredHash = pkg.value(QStringLiteral("contentHash")).toString();
        static const QRegularExpression kSha256Hex(QStringLiteral("^[0-9a-fA-F]{64}$"));
        if (!declaredHash.contains(kSha256Hex)) {
            qCritical().noquote()
                << QStringLiteral("Compatibility package rejected: missing or invalid contentHash: ")
                << pkgPath;
            return 1;
        }
        const QString actualHash = QString::fromLatin1(
            QCryptographicHash::hash(modelBundleJson.toUtf8(), QCryptographicHash::Sha256).toHex());
        if (actualHash.compare(declaredHash, Qt::CaseInsensitive) != 0) {
            qCritical().noquote()
                << QStringLiteral("Compatibility package contentHash mismatch (tampered/corrupted): "
                                  "declared=%1 actual=%2").arg(declaredHash, actualHash);
            return 1;
        }
        qInfo().noquote() << QStringLiteral("Compatibility preview contentHash verified: ")
                          << actualHash;
        QTemporaryFile tmpModel;
        // The compatibility JSON is consumed synchronously; never leave its canonical
        // project source behind as a plaintext temporary file.
        tmpModel.setAutoRemove(true);
        if (!tmpModel.open()) {
            qCritical() << "Cannot create temp file for package model bundle";
            return 1;
        }
        const QByteArray modelBytes = modelBundleJson.toUtf8();
        if (tmpModel.write(modelBytes) != modelBytes.size() || !tmpModel.flush()) {
            qCritical() << "Cannot write complete temporary model bundle";
            return 1;
        }
        tmpModel.close();
        const QString packageId = pkg.value(QStringLiteral("packageId")).toString();
        if (ingestCanonical(filesystemPathFromQString(tmpModel.fileName()),
                            QStringLiteral("package=") + packageId)) {
            auto *iec61499Mgr = new IEC61499RuntimeManager(&engine);
            engine.rootContext()->setContextProperty("iec61499Manager", iec61499Mgr);
            qInfo().noquote()
                << QStringLiteral("COMPAT PREVIEW accepted (not formal signed admission): packageId=")
                << packageId;
        } else {
            qCritical().noquote() << QStringLiteral("Compatibility package canonical ingest rejected: ") << pkgPath;
            return 1;
        }
    } else if (parser.isSet(QStringLiteral("package-dir"))
               || parser.isSet(QStringLiteral("rollback"))
               || parser.isSet(QStringLiteral("recover-stored"))) {
        // P0-E3 / WP05: establish the stable store root and its single writer BEFORE
        // selecting package bytes. Qt project/tag consumption below uses only the
        // re-admitted retained copy, never the mutable distribution directory.
        const QString configuredStore = parser.value(QStringLiteral("runtime-store"));
        const QString defaultStoreBase = QStandardPaths::writableLocation(
            QStandardPaths::AppLocalDataLocation);
        if (configuredStore.isEmpty() && defaultStoreBase.isEmpty()) {
            qCritical() << "Runtime store location unavailable; specify --runtime-store";
            appendStartupLog(QStringLiteral("runtime store location unavailable"));
            return 1;
        }
        const std::filesystem::path storeRoot = !configuredStore.isEmpty()
            ? filesystemPathFromQString(configuredStore)
            : filesystemPathFromQString(defaultStoreBase) / "runtime-state";
        runtimeStoreLock.emplace(storeRoot);
        if (!runtimeStoreLock->locked()) {
            const QString message = QStringLiteral("Runtime store root is not exclusively owned: %1")
                                        .arg(QString::fromStdString(runtimeStoreLock->error()));
            qCritical().noquote() << message;
            appendStartupLog(message);
            return 1;
        }
        activationStore.emplace(storeRoot);
        std::string activationDiag;
        if (!activationStore->recover(&activationDiag) && activationStore->recoveryRequired()) {
            const QString message = QStringLiteral("Runtime activation state requires recovery: %1")
                                        .arg(QString::fromStdString(activationDiag));
            qCritical().noquote() << message;
            appendStartupLog(QStringLiteral("runtime activation: RecoveryRequired"));
            return 1;
        }
        packageRetention.emplace(storeRoot);

        const auto useRetained = [&](const rt::RetainedPackageResult& retained) -> bool {
            auto info = huayan::runtime::package::AdmittedPackageRuntime::admit(
                retained.packageRoot);
            if (!info.ok) {
                qCritical().noquote() << QStringLiteral("Retained package re-admission rejected: ")
                                             << info.error;
                appendStartupLog(QStringLiteral("retained package re-admission rejected: ") + info.error);
                return false;
            }
            if (info.packageId.toStdString() != retained.packageId
                || info.packageDigest.toStdString() != retained.packageDigest) {
                qCritical() << "Retained package identity changed during Qt re-admission";
                appendStartupLog(QStringLiteral("retained package identity mismatch after re-admission"));
                return false;
            }
            admittedPackage = std::move(info);
            admittedPackageDir = qStringFromFilesystemPath(retained.packageRoot);
            return true;
        };

        if (parser.isSet(QStringLiteral("rollback"))) {
            const auto& previous = activationStore->state().previous;
            if (!previous) {
                qCritical() << "Runtime rollback rejected: no previous retained package identity";
                appendStartupLog(QStringLiteral("runtime rollback: no previous selection"));
                return 1;
            }
            const auto rolled = packageRetention->recover(previous->packageId, previous->packageDigest);
            if (!rolled.ok) {
                qCritical().noquote() << QStringLiteral("Runtime rollback recovery rejected: ")
                                             << QString::fromStdString(rolled.error);
                appendStartupLog(QStringLiteral("runtime rollback: retained identity rejected"));
                return 1;
            }
            if (!useRetained(rolled)) {
                return 1;
            }
            formalSelection = FormalSelectionMode::Rollback;
        } else if (parser.isSet(QStringLiteral("recover-stored"))) {
            const auto& active = activationStore->state().active;
            if (!active) {
                qCritical() << "Runtime recovery rejected: no active retained package identity";
                appendStartupLog(QStringLiteral("runtime recovery: no active selection"));
                return 1;
            }
            const auto recovered = packageRetention->recover(active->packageId, active->packageDigest);
            if (!recovered.ok) {
                qCritical().noquote() << QStringLiteral("Runtime retained recovery rejected: ")
                                             << QString::fromStdString(recovered.error);
                appendStartupLog(QStringLiteral("runtime recovery: retained identity rejected"));
                return 1;
            }
            if (!useRetained(recovered)) {
                return 1;
            }
            formalSelection = FormalSelectionMode::Recovered;
        } else {
            const QString packageDir = parser.value(QStringLiteral("package-dir"));
            const auto source = huayan::runtime::package::AdmittedPackageRuntime::admit(
                filesystemPathFromQString(packageDir));
            if (!source.ok) {
                qCritical().noquote()
                    << QStringLiteral("Runtime package-dir admission rejected: ") << source.error;
                appendStartupLog(
                    QStringLiteral("package-dir admission rejected: %1").arg(source.error));
                return 1;
            }
            const auto retained = packageRetention->retain(
                filesystemPathFromQString(packageDir),
                source.packageId.toStdString(),
                source.packageDigest.toStdString());
            if (!retained.ok) {
                qCritical().noquote() << QStringLiteral("Runtime package retention rejected: ")
                                             << QString::fromStdString(retained.error);
                appendStartupLog(QStringLiteral("package retention rejected"));
                return 1;
            }
            if (!useRetained(retained)) {
                return 1;
            }
            const auto& active = activationStore->state().active;
            if (!active) {
                formalSelection = FormalSelectionMode::FirstEnable;
            } else if (parser.isSet(QStringLiteral("switch"))) {
                // Explicit same-package environment/authorization revision change.
                formalSelection = FormalSelectionMode::Switch;
            } else if (active->packageId == retained.packageId
                       && active->packageDigest == retained.packageDigest) {
                formalSelection = FormalSelectionMode::Recovered;
            } else {
                formalSelection = FormalSelectionMode::Switch;
            }
        }

        packageAdmitted = true;
        projectLoadState = QStringLiteral("package-dir-admitted");
        projectLoadMessage = QStringLiteral("formal runtime package admitted from retained store");
        qInfo().noquote()
            << QStringLiteral("Admitted retained formal package: packageId=%1 baseline=%2 typedTags=%3 root=%4 mode=%5")
                   .arg(admittedPackage.packageId, admittedPackage.releaseBaselineId)
                   .arg(admittedPackage.tagDefinitions.size())
                   .arg(admittedPackageDir)
                   .arg(static_cast<int>(formalSelection));
        appendStartupLog(QStringLiteral("retained package admitted: %1").arg(admittedPackage.packageId));

        // F2: render the admitted package's OWN pages through the SAME canonical ingest
        // chain (no fabricated UI / preview substitution). resources/project.json is an
        // integrity-covered package resource read back inside admit().
        if (admittedPackage.projectSourceJson.isEmpty()) {
            qCritical() << "Admitted package carries no canonical project source; refusing to run";
            return 1;
        }
        QTemporaryFile pkgSource;
        pkgSource.setAutoRemove(true);
        if (!pkgSource.open()) {
            qCritical() << "Cannot materialize admitted package canonical source";
            return 1;
        }
        const QByteArray canonicalBytes = admittedPackage.projectSourceJson.toUtf8();
        if (pkgSource.write(canonicalBytes) != canonicalBytes.size() || !pkgSource.flush()) {
            qCritical() << "Failed to write admitted package canonical source";
            return 1;
        }
        pkgSource.close();
        const std::filesystem::path pkgSourcePath =
            filesystemPathFromQString(pkgSource.fileName());
        if (!ingestCanonical(pkgSourcePath,
                             QStringLiteral("package-dir=") + admittedPackage.packageId)) {
            qCritical() << "Admitted package canonical project failed to ingest; refusing to run";
            return 1;
        }
    }

    QString tagServiceError;
    ITagService *tagService = nullptr;

    // Canonical tag authority (G3 anti-corruption adapter wraps it as ITagService).
    huayan::runtime::session::RuntimeSession session;

    // G0.3: a formal package's typed tag authority MUST be the Admission-verified,
    // binding-aligned catalog — never the canonical content.data.tags branch (which
    // could otherwise register first and bypass the typed-catalog validation).
    if (projectLoaded && !packageAdmitted && !parser.isSet(QStringLiteral("tag-backend"))) {
        const auto canonicalTags = huayan::infrastructure::engineering::extractTags(canonicalProject);
        if (!canonicalTags.empty()) {
            auto *adapter = new TagServiceAdapter(session.tagRegistry(), session.tagRegistry(), &app);
            QVariantList projectTags;
            for (const auto &tag : canonicalTags) {
                QVariantMap m;
                m.insert(QStringLiteral("name"), QString::fromStdString(tag.name));
                m.insert(QStringLiteral("dataType"), QString::fromStdString(tag.dataType));
                QVariant tagValue;
                if (!tag.valueJson.empty()) {
                    // #1177 端到端：valueJson 是标量 JSON 文本（如 1.28 / "运行"）。
                    // 裸标量经 QJsonDocument::fromJson 后 toVariant() 会丢失，故包成
                    // {"v":<value>} 对象取标量——确保 project-tag 后端解析出真实值（非 fallback）。
                    const std::string wrapped = std::string("{\"v\":") + tag.valueJson + "}";
                    const QJsonDocument vd = QJsonDocument::fromJson(
                        QByteArray(wrapped.data(), static_cast<int>(wrapped.size())));
                    if (!vd.isNull() && vd.isObject())
                        tagValue = vd.object().value(QStringLiteral("v")).toVariant();
                }
                m.insert(QStringLiteral("value"), tagValue);
                m.insert(QStringLiteral("description"), QString::fromStdString(tag.description));
                m.insert(QStringLiteral("isValid"), tag.isValid);
                projectTags.append(m);
            }

            if (adapter->loadFromVariantList(projectTags, &tagServiceError)) {
                tagService = adapter;
                qInfo() << "Using project-defined static tag set with" << canonicalTags.size()
                        << "tag(s)";
            } else {
                delete adapter;
            }
        }
    }

    // P0-E3: register the admitted package's TYPED tag catalog (real dataTypes from
    // resources/tag-catalog.json) — never a blanket "double" default.
    if (!tagService && packageAdmitted) {
        if (admittedPackage.tagDefinitions.isEmpty()) {
            qCritical() << "Admitted package carries no typed tag catalog; refusing to guess types.";
            return 1;
        }
        // Every binding tag must have a typed catalog definition (no silent gaps).
        for (const QString &bindingTag : admittedPackage.tagPaths) {
            bool covered = false;
            for (const auto &tag : admittedPackage.tagDefinitions) {
                if (tag.name == bindingTag && !tag.dataType.isEmpty()) {
                    covered = true;
                    break;
                }
            }
            if (!covered) {
                qCritical() << "Admitted binding tag has no typed catalog definition:" << bindingTag;
                return 1;
            }
        }
        auto *adapter = new TagServiceAdapter(session.tagRegistry(), session.tagRegistry(), &app);
        QVariantList packageTags;
        for (const auto &tag : admittedPackage.tagDefinitions) {
            QVariantMap m;
            m.insert(QStringLiteral("name"), tag.name);
            m.insert(QStringLiteral("dataType"), tag.dataType);
            m.insert(QStringLiteral("description"), tag.description);
            m.insert(QStringLiteral("isValid"), true);
            packageTags.append(m);
        }
        if (adapter->loadFromVariantList(packageTags, &tagServiceError)) {
            tagService = adapter;
            qInfo() << "Using admitted package typed tag catalog with" << packageTags.size()
                    << "tag(s)";
        } else {
            delete adapter;
        }
    }

    // An admitted formal package must NEVER fall through to the demo/mock backend
    // when its typed catalog cannot be installed. Fail closed instead of silently
    // showing unrelated simulated data as if it belonged to the admitted package.
    if (packageAdmitted && !tagService) {
        appendStartupLog(QStringLiteral("package-dir typed tag initialization failed: %1")
                             .arg(tagServiceError));
        qCritical().noquote()
            << QStringLiteral("Admitted package typed tag initialization failed: %1")
                   .arg(tagServiceError);
        return 1;
    }

    // The actual registered typed catalog must exactly match the admitted
    // package BEFORE any durable ACTIVE marker is published. This immutable
    // domain is used by both the real transport and the owner projection for
    // this process; an empty domain is never interpreted as a wildcard.
    std::shared_ptr<const std::set<std::string>> tagDomain;
    if (packageAdmitted) {
        std::set<std::string> registeredDomain;
        for (const QString &name : tagService->getAllTags()) {
            const auto id = name.toStdString();
            if (id.empty() || QString::fromStdString(id) != name
                || !registeredDomain.insert(id).second) {
                qCritical() << "Runtime registered tag authority contains invalid or duplicate identities";
                appendStartupLog(QStringLiteral("runtime activation: InvalidRegisteredTagDomain"));
                return 1;
            }
        }
        std::set<std::string> packageDomain;
        for (const auto &tag : admittedPackage.tagDefinitions) {
            const auto id = tag.name.toStdString();
            if (id.empty() || QString::fromStdString(id) != tag.name
                || !packageDomain.insert(id).second) {
                qCritical() << "Admitted catalog contains invalid or duplicate tag identities";
                appendStartupLog(QStringLiteral("runtime activation: InvalidAdmittedTagDomain"));
                return 1;
            }
        }
        if (registeredDomain != packageDomain) {
            qCritical() << "Runtime registered tag authority does not match the admitted catalog";
            appendStartupLog(QStringLiteral("runtime activation: TagDomainMismatch"));
            return 1;
        }
        tagDomain = std::make_shared<const std::set<std::string>>(std::move(registeredDomain));
    }

    // Activation runs only AFTER canonical ingest and typed-tag registry succeed.
    // Never publish a durable ACTIVE marker for an unusable runtime project.
    if (packageAdmitted) {
        // G2: durable activation + recovery (reused Draft lifecycle store). A package is a
        // CandidateReadyInactive until a resolved EnvironmentBindingSet authorizes production.
        // Today --broker selects only a TEST profile; it is NOT site authorization.
        // WP05: the selection was recovered from the stable store before any package
        // bytes were consumed. A normal restart with the same retained identity is
        // Recovered mode and MUST NOT call activate() (that would invent a new
        // generation and overwrite previous). Explicit switch/rollback call it below.
        if (!activationStore || activationStore->recoveryRequired()) {
            qCritical().noquote() << QStringLiteral("Runtime activation state requires recovery");
            appendStartupLog(QStringLiteral("runtime activation: RecoveryRequired"));
            return 1;  // A corrupt durable state must not start the MQTT network.
        }
        huayan::infrastructure::runtime::RuntimeCandidate candidate;
        candidate.packageId = admittedPackage.packageId.toStdString();
        candidate.packageDigest = admittedPackage.packageDigest.toStdString();
        candidate.runtimeMarker = "huayan.runtime-package/1";
        const QString broker = parser.value(QStringLiteral("broker"));
        if (!broker.isEmpty()) {
            const std::string bindingSetPath = parser.value(QStringLiteral("binding-set")).toStdString();
            const bool allowTest = parser.isSet(QStringLiteral("allow-test-active"));
            const std::string expectedProfile = parser.value(QStringLiteral("runtime-profile")).toStdString();
            huayan::infrastructure::runtime::RuntimeEnvironmentSelection selection;
            if (allowTest) {
                // Test activation is never a normal Runtime GUI or production release
                // capability. It is used exclusively by the isolated package-selftest
                // harness in a non-Release build; this check precedes activation and
                // the MQTT connection. Do not treat it as a site approval mechanism.
#if defined(NDEBUG)
                qCritical() << "Runtime activation: TEST_ACTIVE is disabled in Release builds";
                appendStartupLog(QStringLiteral("runtime activation: TestModeUnavailable"));
                return 1;
#else
                if (!parser.isSet(QStringLiteral("package-selftest"))) {
                    qCritical() << "Runtime activation: TEST_ACTIVE requires package-selftest";
                    appendStartupLog(QStringLiteral("runtime activation: TestModeRequiresSelftest"));
                    return 1;
                }
#endif
                // DEV ONLY: built-in TEST binding set. Never a site authorization.
                selection.bindingSetId = "test";
                selection.revision = 1;
                selection.runtimeProfileId = "test";
                selection.nonSecretDigest = admittedPackage.packageDigest.toStdString();
                appendStartupLog(QStringLiteral("runtime package TEST_ACTIVE (dev; not site-authorized)"));
            } else if (!bindingSetPath.empty()) {
                // Resolve the authorized EnvironmentBindingSet against the admitted package's
                // environment requirements; resolution failure fails closed (no broker).
                huayan::infrastructure::runtime::EnvironmentBindingResolver resolver;
                const auto resolution = resolver.resolveFile(
                    admittedPackage.environmentRequirements,
                    filesystemPathFromQString(parser.value(QStringLiteral("binding-set"))), expectedProfile);
                if (!resolution.resolved || !resolution.bindingSet) {
                    for (const auto &d : resolution.diagnostics) {
                        qCritical().noquote() << QStringLiteral("BINDING RESOLUTION: ")
                                             << QString::fromStdString(d.message);
                    }
                    appendStartupLog(QStringLiteral("runtime activation: EnvironmentBindingUnresolved"));
                    return 1;
                }
                // Use the EXACT predicate exercised by the Qt-free native
                // B2 tests. Do not duplicate or reinterpret the binding format:
                // formal packages declare mqtt / huayan.mqtt/1 + endpoint.
                if (!huayan::infrastructure::runtime::EnvironmentBindingResolver::
                        authorizesSingleMqttBroker(*resolution.bindingSet, broker.toStdString())) {
                    qCritical() << "MQTT_ENDPOINT_UNAUTHORIZED: Runtime broker is not the single authorized MQTT endpoint";
                    appendStartupLog(QStringLiteral("runtime activation: BrokerBindingMismatch"));
                    return 1;
                }
                selection.bindingSetId = resolution.bindingSet->bindingSetId;
                selection.revision = resolution.bindingSet->revision;
                selection.runtimeProfileId = resolution.bindingSet->runtimeProfileId;
                selection.nonSecretDigest = resolution.bindingSet->nonSecretDigest;
            } else {
                // --broker without an authorized binding set is an unauthorized connection.
                qCritical().noquote() << QStringLiteral(
                    "Runtime activation: --broker requires --binding-set or --allow-test-active; "
                    "refusing unauthorized connection");
                appendStartupLog(QStringLiteral("runtime activation: UnauthorizedBrokerRejected"));
                return 1;
            }
            candidate.environment = selection;
            const auto& persisted = activationStore->state();
            if (formalSelection == FormalSelectionMode::Recovered) {
                // Ordinary restart: same retained identity only restores the existing
                // selection. No activate(), no generation bump, no previous rewrite.
                if (!persisted.active
                    || persisted.active->packageId != candidate.packageId
                    || persisted.active->packageDigest != candidate.packageDigest
                    || !persisted.environment || *persisted.environment != selection) {
                    qCritical().noquote() << QStringLiteral(
                        "Runtime activation recovery: persisted identity/binding drift");
                    appendStartupLog(QStringLiteral("runtime activation: RecoveryRequired (identity/binding drift)"));
                    return 1;
                }
                appendStartupLog(QStringLiteral("runtime package ACTIVE-RECOVERED: %1 (bindingSetId=%2 rev=%3 profile=%4)")
                                     .arg(admittedPackage.packageId)
                                     .arg(QString::fromStdString(selection.bindingSetId))
                                     .arg(selection.revision)
                                     .arg(QString::fromStdString(selection.runtimeProfileId)));
            } else {
                if (formalSelection == FormalSelectionMode::Rollback
                    && (!persisted.previous
                        || persisted.previous->packageId != candidate.packageId
                        || persisted.previous->packageDigest != candidate.packageDigest)) {
                    qCritical() << "Runtime rollback rejected: retained identity is not the previous selection";
                    appendStartupLog(QStringLiteral("runtime rollback: identity mismatch"));
                    return 1;
                }
                const auto commit = activationStore->activate(candidate, selection.runtimeProfileId);
                if (commit.status == rt::ActivationCommitStatus::Committed) {
                    appendStartupLog(QStringLiteral("runtime package ACTIVE: %1 (bindingSetId=%2 rev=%3 profile=%4 mode=%5)")
                                         .arg(admittedPackage.packageId)
                                         .arg(QString::fromStdString(selection.bindingSetId))
                                         .arg(selection.revision)
                                         .arg(QString::fromStdString(selection.runtimeProfileId))
                                         .arg(static_cast<int>(formalSelection)));
                } else {
                    appendStartupLog(QStringLiteral("runtime package activation deferred: ")
                                     + QString::fromStdString(commit.diagnostic));
                    return 1;  // Do not connect to a broker when activation did not commit.
                }
            }
        } else {
                appendStartupLog(QStringLiteral(
                    "runtime package CandidateReadyInactive (no broker; inactive)"));
        }
    }

    // Actual data-source provenance: a default/explicit mock tag store is
    // simulated even when the transport is offline. A canonical or admitted
    // typed tag authority is not mock merely because the broker is offline.
    bool mockTagBackendActive = false;
    if (!tagService) {
        const QString backend = parser.value(QStringLiteral("tag-backend"));
        if (backend == QStringLiteral("mock")) {
            // #1020 convergence: the mock/demo backend is now sourced from the
            // canonical Qt-free MockTagStore (single demo-data authority) and
            // exposed through the canonical TagServiceAdapter. The legacy
            // MockTagService has been retired (consumers migrated in slices
            // 5b/5c; the class itself is deleted in slice 5d).
            auto *adapter = new TagServiceAdapter(session.tagRegistry(), session.tagRegistry(), &app);
            auto *demoStore = new huayan::tagstore::MockTagStore();  // process-lifetime

            // Seed the canonical adapter from the canonical demo store.
            QVariantList demoTags;
            for (const auto &snap : demoStore->findAll()) {
                QVariantMap m;
                m.insert(QStringLiteral("name"),
                         QString::fromStdString(snap.definition.id.value));
                QString dt = QStringLiteral("double");
                if (snap.definition.dataType == huayan::domain::tag::TagDataType::Int64) {
                    dt = QStringLiteral("int");
                } else if (snap.definition.dataType == huayan::domain::tag::TagDataType::Bool) {
                    dt = QStringLiteral("bool");
                } else if (snap.definition.dataType == huayan::domain::tag::TagDataType::String) {
                    dt = QStringLiteral("string");
                }
                m.insert(QStringLiteral("dataType"), dt);
                QVariant v;
                const huayan::domain::tag::TagValue &val = snap.value;
                if (std::holds_alternative<bool>(val)) {
                    v = QVariant(std::get<bool>(val));
                } else if (std::holds_alternative<std::int64_t>(val)) {
                    v = QVariant(static_cast<qint64>(std::get<std::int64_t>(val)));
                } else if (std::holds_alternative<double>(val)) {
                    v = QVariant(std::get<double>(val));
                } else if (std::holds_alternative<std::string>(val)) {
                    v = QVariant(QString::fromStdString(std::get<std::string>(val)));
                }
                m.insert(QStringLiteral("value"), v);
                m.insert(QStringLiteral("quality"), static_cast<int>(snap.sampleQuality));
                m.insert(QStringLiteral("description"),
                         QString::fromStdString(snap.definition.description));
                demoTags.append(m);
            }

            if (!adapter->loadFromVariantList(demoTags, &tagServiceError)) {
                delete adapter;
                delete demoStore;
                adapter = nullptr;
            } else {
                tagService = adapter;
                mockTagBackendActive = true;

                // Drive live simulation through the canonical store.
                auto pushOne = [](huayan::tagstore::MockTagStore *store,
                                 TagServiceAdapter *svc, const std::string &id) {
                    const auto s = store->findById(id);
                    if (!s) {
                        return;
                    }
                    QVariant v;
                    const huayan::domain::tag::TagValue &val = s->value;
                    if (std::holds_alternative<bool>(val)) {
                        v = QVariant(std::get<bool>(val));
                    } else if (std::holds_alternative<std::int64_t>(val)) {
                        v = QVariant(static_cast<qint64>(std::get<std::int64_t>(val)));
                    } else if (std::holds_alternative<double>(val)) {
                        v = QVariant(std::get<double>(val));
                    } else if (std::holds_alternative<std::string>(val)) {
                        v = QVariant(QString::fromStdString(std::get<std::string>(val)));
                    }
                    const auto q =
                        static_cast<::SampleQuality>(static_cast<int>(s->sampleQuality));
                    svc->updateRuntimeSample(QString::fromStdString(id), v, q, 0,
                                             QStringLiteral("mock"));
                };
                pushOne(demoStore, adapter, "pressure");
                pushOne(demoStore, adapter, "motor_status");
                pushOne(demoStore, adapter, "tank_level");

                auto *simTimer = new QTimer(&app);
                QObject::connect(simTimer, &QTimer::timeout, &app,
                                 [demoStore, adapter, pushOne]() {
                                     demoStore->simulateTick();
                                     for (const std::string &id :
                                          {std::string{"pressure"},
                                           std::string{"motor_status"},
                                           std::string{"tank_level"}}) {
                                         pushOne(demoStore, adapter, id);
                                     }
                                 });
                simTimer->start(1000);
            }
        } else {
            auto *adapter = new TagServiceAdapter(session.tagRegistry(), session.tagRegistry(), &app);
            const QString tagFile = parser.value(QStringLiteral("tag-file"));
            if (!tagFile.isEmpty() && !adapter->loadFromFile(tagFile, &tagServiceError)) {
                delete adapter;
                adapter = nullptr;
            }
            if (adapter) {
                tagService = adapter;
            }
        }
    }

    if (!tagService) {
        // #1438 F1：S0 真实监控禁止静默 mock 兜底——后端不可用即 fail-closed 拒绝启动。
        // 显式 `--tag-backend mock` 仍可用于仿真（TagServiceFactory 策略：mock 永不隐式选中）。
        appendStartupLog(QStringLiteral("tag backend unavailable: %1").arg(tagServiceError));
        qCritical().noquote()
            << QStringLiteral("Tag backend unavailable: %1").arg(tagServiceError);
        qCritical() << "Refusing to start with implicit mock data (S0 fail-closed). "
                       "Use --tag-backend mock for an explicit simulation run.";
        return 1;
    }

    // #1020：legacy MockTagService/StaticTagService 的 QML 类型注册已随 legacy 类
    // 退役一并移除——QML 仅经上下文属性与 RuntimeDataBridge 消费 ITagService，
    // 没有任何 QML 文件以类型名实例化这两个 legacy 类。

    // ── 创建 RuntimeDataBridge（唯一数据桥接） ──────────────────
    auto *runtimeDataBridge = new RuntimeDataBridge(tagService, &app);

    // ── 创建 BindingEngine（绑定引擎） ────────────────────────
    auto *bindingEngine = new BindingEngine(&app);
    bindingEngine->setDataBridge(runtimeDataBridge);

    // ── 创建 ActionExecutor（动作执行器） ──────────────────────
    auto *actionExecutor = new ActionExecutor(&app);
    actionExecutor->setDataBridge(runtimeDataBridge);

    // ── 创建 FlowRuntime（流程运行时） ────────────────────────
    auto *flowRuntime = new FlowRuntime(bindingEngine, actionExecutor, runtimeDataBridge, &app);
    flowRuntime->initialize();

    // ── 创建并初始化 AlarmService（告警状态机）───-----------─
    auto *alarmService = new AlarmService(tagService, &app);

    // ── #2836 D91-a=A（混合最小接线）：告警端口适配器（包既有服务 ⇒ **同源**）+ 端口外观 ──
    // 端口实参**必须**是本适配器：若改用 MonitorAlarmService（独立 MonitorRepository），
    // 则"确认"写 A 存储、QML `activeAlarms()` 读 B 存储 ⇒ 点确认后告警不消失（分离存储缺陷）。
    auto *alarmPortAdapter = new huayan::adapters::alarm::LegacyAlarmPortAdapter(*alarmService);
    auto *alarmServiceFacade =
        new huayan::runtime::alarm::AlarmServiceFacade(*alarmPortAdapter, *alarmService, &app);

    // ── 从项目加载告警规则 ──────────────────────────────────
    if (projectLoaded) {
        const auto canonicalAlarms =
            huayan::infrastructure::engineering::extractAlarmRules(canonicalProject);
        if (!canonicalAlarms.empty()) {
            // Alarm 服务实现属 #973 不做范围；此处仅把 canonical 抽取结果转换为
            // huayan::runtime::alarm::AlarmRule（与既有 alarmRuleFromJson 等价映射）。
            auto toCondition = [](const std::string &s) -> huayan::runtime::alarm::AlarmCondition {
                if (s == "<")  return huayan::runtime::alarm::AlarmCondition::LessThan;
                if (s == ">=") return huayan::runtime::alarm::AlarmCondition::GreaterOrEqual;
                if (s == "<=") return huayan::runtime::alarm::AlarmCondition::LessOrEqual;
                if (s == "==") return huayan::runtime::alarm::AlarmCondition::Equal;
                if (s == "!=") return huayan::runtime::alarm::AlarmCondition::NotEqual;
                return huayan::runtime::alarm::AlarmCondition::GreaterThan;
            };
            auto toPriority = [](const std::string &s) -> huayan::runtime::alarm::AlarmPriority {
                if (s == "low")      return huayan::runtime::alarm::AlarmPriority::Low;
                if (s == "high")     return huayan::runtime::alarm::AlarmPriority::High;
                if (s == "critical") return huayan::runtime::alarm::AlarmPriority::Critical;
                return huayan::runtime::alarm::AlarmPriority::Medium;
            };

            QList<huayan::runtime::alarm::AlarmRule> alarmRules;
            for (const auto &r : canonicalAlarms) {
                huayan::runtime::alarm::AlarmRule rule;
                rule.id = QString::fromStdString(r.id);
                rule.tagName = QString::fromStdString(r.tagName);
                rule.condition = toCondition(r.condition);
                rule.threshold = r.threshold;
                rule.priority = toPriority(r.priority);
                rule.message = QString::fromStdString(r.message);
                rule.enabled = r.enabled;
                rule.hysteresis = r.hysteresis;
                alarmRules.append(rule);
            }
            alarmService->addAlarmRules(alarmRules);
            qInfo() << "AlarmService: loaded" << alarmRules.size() << "alarm rules from project";
        }
    }

    // ── 创建 MqttDataBridge 并连接到 RuntimeDataBridge ──────
    // 数据流: adapter 边界(MQTT 会话) → IRuntimeMessagingPort →
    //         MqttDataBridge(投影) → RuntimeDataBridge → ITagService → AlarmService
    // #1187：Runtime 不再持有 MQTT 会话；协议会话由已批准的 adapter 边界
    // (src/adapters/mqtt-bridge, paho.mqtt.c) 拥有，此处仅注入 Qt-free port。
    // Only the formally admitted package uses the immutable scoped path.
    // The established non-admitted developer/legacy projection is unchanged.
    std::shared_ptr<huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter> messagingPort;
    huayan::dashboard::MqttDataBridge *mqttDataBridge = nullptr;
    if (packageAdmitted) {
        messagingPort =
            std::make_shared<huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter>(tagDomain);
        mqttDataBridge = new huayan::dashboard::MqttDataBridge(
            std::move(messagingPort), tagDomain, runtimeDataBridge, &app);
    } else {
        messagingPort = std::make_shared<huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter>();
        mqttDataBridge = new huayan::dashboard::MqttDataBridge(std::move(messagingPort), &app);
    }
    QObject::connect(mqttDataBridge, &huayan::dashboard::MqttDataBridge::tagUpdated,
        [runtimeDataBridge, mqttDataBridge, packageAdmitted](const QString &tagPath, double value,
                                          int quality, qint64 timestamp) {
            // Formal real samples are accepted once by the authority in the
            // scoped owner projection. Preserve the old developer/mock route.
            if (!packageAdmitted || mqttDataBridge->mockMode())
                runtimeDataBridge->applySample(tagPath, QVariant(value), quality, timestamp,
                                               QStringLiteral("mqtt"));
        });

    // #1177 ENG-P0·Runtime 纵向：启动即按 --broker 自动连接 broker，使真实数据纵向
    // （外部 publisher → huayan/v1/tags/# → 权威 tag 库 → 看板实时值）在 D0/D1/CI 一键贯通，
    // 无需手动点击连接。缺省（无 --broker）保持原行为：真实模式但不自动连接。
    const QString brokerUri = parser.value(QStringLiteral("broker"));
    // Runtime startup has already evaluated the EnvironmentBindingSet. Persist
    // the result in the C++-owned bridge so a QML button, brokerUrl property
    // write or reconnect cannot bypass startup admission. An admitted formal
    // package with no approved broker is CandidateReadyInactive and may NEVER
    // establish a new site session from the GUI.
    if (packageAdmitted) {
        mqttDataBridge->enforcePackageBrokerAuthorization(brokerUri);
    }
    if (!brokerUri.isEmpty()) {
        mqttDataBridge->setBrokerUrl(brokerUri);
        QTimer::singleShot(0, mqttDataBridge, [mqttDataBridge]() {
            mqttDataBridge->connectToBroker();
        });
        qInfo() << "Runtime will auto-connect to the qualified broker on startup";
    }

    // P0-E3 (#2966 environment isolation): a package is NOT an authorization to
    // connect to a site. Package dataConnections endpoints are candidates only.
    if (packageAdmitted && brokerUri.isEmpty()) {
        qWarning().noquote()
            << "Package admitted but no approved --broker provided; environment is "
               "CandidateReadyInactive (no site connection; package endpoints are not auto-used).";
        appendStartupLog(
            QStringLiteral("environment: CandidateReadyInactive (no approved broker)"));
    }

    // #1438 finding 3：将 MQTT 会话/连接态投影进同一 Runtime authority。
    // Disconnect/Error ⇒ 已观测样本变 Stale（保留 value 与 SampleQuality）；
    // 仅重连（Connecting/Connected）永不恢复 Fresh；只有新 accepted sample（applySample）
    // 才能恢复。连接态独立落在 connectivity 轴，绝不折回 sample quality。
    QObject::connect(mqttDataBridge,
        &huayan::dashboard::MqttDataBridge::runtimeConnectionStateChanged,
        [runtimeDataBridge](int state) {
            using huayan::runtime::messaging::ConnectionState;
            const auto connection = static_cast<ConnectionState>(state);
            TagConnectivity connectivity = TagConnectivity::Unknown;
            switch (connection) {
            case ConnectionState::Disconnected: connectivity = TagConnectivity::Disconnected; break;
            case ConnectionState::Connecting:    connectivity = TagConnectivity::Connecting;   break;
            case ConnectionState::Connected:     connectivity = TagConnectivity::Connected;    break;
            case ConnectionState::Error:         connectivity = TagConnectivity::Error;        break;
            case ConnectionState::Unknown:
            default:                             connectivity = TagConnectivity::Unknown;      break;
            }
            runtimeDataBridge->applySourceConnectivity(connectivity);
        });

    // P0-E3 process-level evidence: headless admitted-package + real MQTT session.
    // No QML window is created (returns before engine.load), so it never steals the
    // operator desktop; used by the vertical process test.
    if (parser.isSet(QStringLiteral("package-selftest"))) {
        // --expect-tag / --expect-value accept comma-separated parallel specs:
        //   --expect-tag pressure,flow_rate --expect-value 42.5,86.5
        // A single spec remains backward compatible. Each path must reach the
        // authoritative state independently with its own expected value.
        const QStringList expectTags = parser.value(QStringLiteral("expect-tag"))
            .split(QLatin1Char(','), Qt::SkipEmptyParts);
        const QStringList expectTexts = parser.value(QStringLiteral("expect-value"))
            .split(QLatin1Char(','), Qt::SkipEmptyParts);
        const int timeoutMs = parser.value(QStringLiteral("selftest-timeout-ms")).toInt();
        if (!packageAdmitted || brokerUri.isEmpty() || expectTags.isEmpty()
            || expectTexts.size() != expectTags.size()) {
            qCritical() << "package-selftest requires --package-dir, --broker and "
                           "matching --expect-tag/--expect-value lists";
            return 2;
        }
        struct Expect { QString tag; double value; };
        QList<Expect> expects;
        for (int i = 0; i < expectTags.size(); ++i) {
            bool ok = false;
            const double v = expectTexts.at(i).trimmed().toDouble(&ok);
            if (!ok) {
                qCritical() << "package-selftest invalid expected value for" << expectTags.at(i);
                return 2;
            }
            expects.append({expectTags.at(i).trimmed(), v});
        }
        bool passed = false;
        QEventLoop loop;
        QTimer poll;
        poll.setInterval(50);
        QObject::connect(&poll, &QTimer::timeout, &loop, [&]() {
            for (const Expect& e : expects) {
                const QVariantMap info = runtimeDataBridge->getTagInfo(e.tag);
                const double value = runtimeDataBridge->getTagValue(e.tag).toDouble();
                // A selftest channel only counts as proven when the value reaches
                // authoritative state with good sample quality, fresh timestamp,
                // and a live connection. Bad/unknown quality or a disconnected
                // source must never print SELFTEST PASS.
                if (std::abs(value - e.value) > 1e-6
                    || info.value(QStringLiteral("sampleQuality")).toString()
                           != QStringLiteral("good")
                    || info.value(QStringLiteral("freshness")).toString()
                           != QStringLiteral("fresh")
                    || info.value(QStringLiteral("connectivity")).toString()
                           != QStringLiteral("connected"))
                    return;
            }
            passed = true;
            int index = 0;
            for (const Expect& e : expects) {
                const QVariantMap info = runtimeDataBridge->getTagInfo(e.tag);
                qInfo().noquote()
                    << QStringLiteral("SELFTEST PASS channel=%1 tag=%2 value=%3 dataType=%4 "
                                      "sampleQuality=%5 freshness=%6 connectivity=%7")
                           .arg(++index).arg(e.tag)
                           .arg(runtimeDataBridge->getTagValue(e.tag).toDouble())
                           .arg(info.value(QStringLiteral("dataType")).toString())
                           .arg(info.value(QStringLiteral("sampleQuality")).toString())
                           .arg(info.value(QStringLiteral("freshness")).toString())
                           .arg(info.value(QStringLiteral("connectivity")).toString());
            }
            loop.quit();
        });
        QTimer::singleShot(timeoutMs, &loop, [&]() {
            QStringList pending;
            for (const Expect& e : expects)
                pending << e.tag;
            qCritical().noquote()
                << QStringLiteral("SELFTEST FAIL timeout waiting for tags=%1")
                       .arg(pending.join(QLatin1Char(',')));
            loop.quit();
        });
        poll.start();
        loop.exec();
        const QVariantList pages = projectDocument.value(QStringLiteral("pages")).toList();
        if (!passed || pages.isEmpty()) {
            qInfo().noquote() << QStringLiteral("SELFTEST FAIL passed=%1 channels=%2 pages=%3")
                                     .arg(passed)
                                     .arg(expects.size())
                                     .arg(pages.size());
            return 1;
        }
        qInfo().noquote() << QStringLiteral("SELFTEST VISUAL channels=%1 pages=%2")
                                 .arg(expects.size()).arg(pages.size());
        return 0;
    }

    // ── #2917 S0 Trial Bundle：将监测引擎接入运行时受控投影 ──
    // 消费 MqttDataBridge 的公开 Qt 信号（多消费者投影），不占用端口唯一 sink，
    // 因此不破坏既有数据流。样本携自身质量入监测（三轴分离，#3029：非 Good 记录质量而非丢弃）、连接态驱动 stale。
    {
        auto *s0Bridge = new huayan::runtime::s0::S0TrialBundleQmlBridge(&app);
        // 从内嵌资源读取已批准参考泵 canonical 文档
        QFile s0Res(QStringLiteral(":/apps/runtime/qml/trialbundle/reference-pump.json"));
        if (s0Res.open(QIODevice::ReadOnly)) {
            QTemporaryFile s0Tmp;
            // loadReferencePump consumes the canonical sample synchronously.
            s0Tmp.setAutoRemove(true);
            if (s0Tmp.open()) {
                s0Tmp.write(s0Res.readAll());
                s0Tmp.close();
                s0Bridge->loadReferencePump(s0Tmp.fileName());
            }
        }
        QObject::connect(mqttDataBridge, &huayan::dashboard::MqttDataBridge::tagUpdated,
            s0Bridge, [s0Bridge](const QString &tagPath, double value, int quality, qint64) {
                s0Bridge->applyProjection(tagPath, value, quality);
            });
        QObject::connect(mqttDataBridge,
            &huayan::dashboard::MqttDataBridge::runtimeConnectionStateChanged,
            s0Bridge, [s0Bridge](int state) {
                using huayan::runtime::messaging::ConnectionState;
                s0Bridge->setConnected(static_cast<ConnectionState>(state)
                    == ConnectionState::Connected);
            });
        engine.rootContext()->setContextProperty(QStringLiteral("s0TrialBundle"), s0Bridge);
        qInfo() << "S0 Trial Bundle: monitor wired to runtime controlled projection";
    }

    // ── 创建并初始化 HistoryService（趋势/历史数据采样 + 文件持久化）───
    // #2836 D89（最小真实接线）：trendService 经应用层端口 ITrendService。
    // 端口实现 = MonitorTrendService（片 b4）；既有 HistoryService 仅承担端口未覆盖能力
    // （setProjectDir 历史落盘目录）。QML 未消费 trendService ⇒ 无 UI 行为变更。
    auto *trendLegacy = new HistoryService(tagService, &app);
    auto *trendPortRepo = new huayan::infrastructure::runtime::MonitorRepository(
        (QDir::tempPath() + QStringLiteral("/huayan_runtime_monitor")).toStdString());
    auto *trendPortImpl = new huayan::infrastructure::runtime::MonitorTrendService(*trendPortRepo);
    auto *trendService =
        new huayan::runtime::trend::TrendServiceFacade(*trendPortImpl, trendLegacy, &app);
    if (!projectPath.isEmpty()) {
        const QString projectDir = QFileInfo(projectPath).absolutePath();
        trendLegacy->setProjectDir(projectDir);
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
    // #2836 D91-a=A：QML `alarmService` 改指**端口外观**（原名不变；acknowledgeAlarm 经端口，其余走既有）。
    engine.rootContext()->setContextProperty("alarmService", alarmServiceFacade);
    engine.rootContext()->setContextProperty("mqttDataBridge", mqttDataBridge);
    engine.rootContext()->setContextProperty(
        "runtimeMockTagBackendActive", mockTagBackendActive);
    // The S0 Trial Bundle is an engineering aid, NOT a product Runtime page.
    // Do not expose its entrance on a loaded project, formally admitted
    // package, PRODUCTION trust binary or Release configuration. Hiding this
    // UI is not a substitute for the existing native package-admission gate.
    bool runtimeTrialUiEnabled = false;
#if !defined(NDEBUG)
    runtimeTrialUiEnabled =
        !huayan::infrastructure::runtime::isProductionTrustDomain()
        && !projectLoaded && !packageAdmitted
        && !parser.isSet(QStringLiteral("project"))
        && !parser.isSet(QStringLiteral("package"))
        && !parser.isSet(QStringLiteral("package-dir"));
#endif
    engine.rootContext()->setContextProperty(
        "runtimeTrialUiEnabled", runtimeTrialUiEnabled);
    engine.rootContext()->setContextProperty("trendService", trendService);
    engine.rootContext()->setContextProperty("widgetFactory", &widgetFactory);
    engine.rootContext()->setContextProperty("projectDocument", projectDocument);
    engine.rootContext()->setContextProperty("runtimeProjectDocument", projectDocument);
    // #983：把 canonical 加载状态显式交给 QML，使 CLI/日志/错误 UI 使用同一事实
    // （legacy-migration-required / unsupported / invalid / I-O 都会进入 Error 态）。
    engine.rootContext()->setContextProperty("runtimeProjectLoadState", projectLoadState);
    engine.rootContext()->setContextProperty("runtimeProjectLoadMessage", projectLoadMessage);
    engine.rootContext()->setContextProperty("runtimeProjectLoadDetail", projectLoadDetail);
    // #1177 阶段②：暴露 canonical 加载器给 QML，使「打开工程」流程真正摄取 .hy
    // （复用 #983 唯一 canonical 加载链，fail-closed，绝不回落 legacy）。
    // QML FileDialog cannot bypass the same PRODUCTION trust-domain guard.
    const bool previewAllowed =
        !huayan::infrastructure::runtime::isProductionTrustDomain();
    auto* runtimeProjectLoader =
        new huayan::runtime::RuntimeProjectLoader(&engine, previewAllowed);
    engine.rootContext()->setContextProperty(
        QStringLiteral("runtimeProjectLoader"), runtimeProjectLoader);
    // #2727：产品版本唯一权威（构建期 HUAYAN_PRODUCT_VERSION）交给 QML，
    // 避免欢迎页保留与真实制品不符的硬编码版本字符串。
    engine.rootContext()->setContextProperty(
        "huayanProductVersion", QStringLiteral(HUAYAN_PRODUCT_VERSION));
    
    // 设置 QML 资源与相对 import 路径
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));
    
    // 追加应用目录与其 qml 子目录到 import 路径
    const QString appDir = QCoreApplication::applicationDirPath();
    engine.addImportPath(appDir);
    engine.addImportPath(appDir + QStringLiteral("/qml"));
    engine.addImportPath(QDir(appDir).filePath(QStringLiteral("../qml")));
    // 捕获并记录 QML 警告
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, &app, [&appendStartupLog](const QList<QQmlError> &warnings) {
        for (const QQmlError &warning : warnings) {
            appendStartupLog(QStringLiteral("qml warning: %1").arg(warning.toString()));
            qWarning() << "QML Warning:" << warning.toString();
        }
    });

    // 加载运行壳 HyRuntimeApp.qml（页面状态 welcome/loading/running/error）
    const QUrl url(QStringLiteral("qrc:/apps/runtime/qml/app/HyRuntimeApp.qml"));
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        appendStartupLog(QStringLiteral("engine root object empty"));
        qWarning() << "Failed to load QML file:" << url.toString();
        // 根部加载失败时回退到错误页
        const QUrl errorUrl(QStringLiteral("qrc:/apps/runtime/qml/app/HyErrorPage.qml"));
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
    if (engine.rootObjects().isEmpty()) {
        appendStartupLog(QStringLiteral("unexpected empty rootObjects at show step"));
        qCritical() << "Runtime root object unexpectedly empty at show step";
        return -1;
    }
    QObject *rootObject = engine.rootObjects().constFirst();
    const QString screenshotPath = parser.value(QStringLiteral("screenshot-path"));
    // A colorful welcome/error frame is not proof of an explicitly requested
    // engineering project or formally admitted package. Never save such a
    // frame as successful Runtime visual evidence.
    if (!screenshotPath.isEmpty()
        && (parser.isSet(QStringLiteral("project"))
            || parser.isSet(QStringLiteral("package"))
            || parser.isSet(QStringLiteral("package-dir")))
        && !projectLoaded) {
        qCritical() << "Screenshot failed: requested Runtime input did not load";
        return 3;
    }
    const QString screenshotLiveTag = parser.value(QStringLiteral("screenshot-live-tag")).trimmed();
    const bool proveLiveGui = parser.isSet(QStringLiteral("screenshot-live-tag"));
    // Partial live-proof arguments must fail, never silently downgrade into
    // the ordinary offline screenshot path with a successful PNG.
    const bool anyLiveProofOption =
        proveLiveGui || parser.isSet(QStringLiteral("screenshot-live-value"))
        || parser.isSet(QStringLiteral("screenshot-live-timeout-ms"));
    if (anyLiveProofOption && !proveLiveGui) {
        qCritical() << "LIVE_GUI_PROOF_DENIED: live evidence options require a tag";
        return 3;
    }
    double screenshotLiveValue = 0.0;
    int screenshotLiveTimeoutMs = 15000;
    if (proveLiveGui) {
        // The broker session, subscription ACK and first accepted sample are
        // three distinct facts. Fixed sleep followed by a valid PNG proves
        // NONE of them. This opt-in evidence mode may not be used for mock,
        // raw projects or an unactivated/unapproved formal directory.
        if (screenshotPath.isEmpty() || !parser.isSet(QStringLiteral("screenshot-live-value"))
            || screenshotLiveTag.isEmpty() || !packageAdmitted
            || brokerUri.isEmpty() || mockTagBackendActive) {
            qCritical() << "LIVE_GUI_PROOF_DENIED: require screenshot, admitted formal "
                           "package, approved broker and explicit expected tag/value";
            return 3;
        }
        if (!admittedPackage.tagPaths.contains(screenshotLiveTag)) {
            qCritical() << "LIVE_GUI_PROOF_DENIED: tag outside admitted binding catalog"
                        << screenshotLiveTag;
            return 3;
        }
        bool validValue = false;
        screenshotLiveValue =
            parser.value(QStringLiteral("screenshot-live-value")).toDouble(&validValue);
        bool validTimeout = false;
        screenshotLiveTimeoutMs =
            parser.value(QStringLiteral("screenshot-live-timeout-ms")).toInt(&validTimeout);
        if (!validValue || !std::isfinite(screenshotLiveValue)
            || !validTimeout || screenshotLiveTimeoutMs < 1000
            || screenshotLiveTimeoutMs > 120000) {
            qCritical() << "LIVE_GUI_PROOF_DENIED: invalid expected value or timeout";
            return 3;
        }
    }
    if (rootObject) {
        QWindow *window = qobject_cast<QWindow*>(rootObject);
        if (window) {
            window->show();
            appendStartupLog(QStringLiteral("runtime window shown"));
            qInfo() << "Runtime window shown successfully";

            if (!screenshotPath.isEmpty()) {
                QQuickWindow *qw = qobject_cast<QQuickWindow*>(window);
                if (!qw || !qw->contentItem()) {
                    qCritical() << "Screenshot failed: Runtime root has no QQuickWindow/contentItem";
                    return 3;
                }
                int delayMs = parser.value(QStringLiteral("screenshot-delay-ms")).toInt();
                if (delayMs < 100) delayMs = 100;
                const bool showDiag = parser.isSet(QStringLiteral("screenshot-show-diag"));
                if (showDiag) {
                    QObject *runtimeWin = nullptr;
                    for (QObject *child : rootObject->children()) {
                        if (child->property("diagnosticsVisible").isValid()) {
                            runtimeWin = child;
                            break;
                        }
                    }
                    if (!runtimeWin || !runtimeWin->setProperty("diagnosticsVisible", true)) {
                        qCritical() << "Screenshot failed: diagnostics panel unavailable";
                        return 3;
                    }
                }
                const QString screenshotPage = parser.value(QStringLiteral("screenshot-page"));
                const bool requiresRealScene =
                    parser.isSet(QStringLiteral("project"))
                    || parser.isSet(QStringLiteral("package"))
                    || parser.isSet(QStringLiteral("package-dir"));
                const auto captureFunc = [qw, rootObject, requiresRealScene,
                                          screenshotPath, &app]() {
                    // If a real project/package was explicitly requested,
                    // the welcome screen, blank preview or error page is not
                    // a legitimate Runtime screenshot evidence artifact.
                    if (requiresRealScene) {
                        QObject *scene = rootObject->findChild<QObject*>(
                            QStringLiteral("runtimeScene"));
                        if (!scene || !scene->property("hasCurrentPage").toBool()
                            || scene->property("currentPageId").toString().isEmpty()) {
                            qCritical() << "Screenshot failed: no loaded Runtime scene/page";
                            app.exit(3);
                            return;
                        }
                    }
                    // Capture the QML root item so the hidden --geometry aid is
                    // honored even when the root declares its own fixed size.
                    QQuickItem *item = qw->contentItem();
                    if (!item) {
                        qCritical() << "Screenshot failed: no capturable root/contentItem";
                        app.exit(3);
                        return;
                    }
                    auto grabResult = item->grabToImage();
                    if (!grabResult) {
                        qCritical() << "Screenshot failed: grabToImage unavailable";
                        app.exit(3);
                        return;
                    }
                    auto finished = std::make_shared<bool>(false);
                    QObject::connect(grabResult.data(), &QQuickItemGrabResult::ready,
                                     &app, [grabResult, screenshotPath, &app, finished]() {
                        if (*finished) return;
                        *finished = true;
                        const QImage image = grabResult->image();
                        if (image.isNull() || !image.save(screenshotPath, "PNG")) {
                            qCritical() << "Screenshot failed: empty image or PNG write error"
                                        << screenshotPath;
                            app.exit(3);
                            return;
                        }
                        qInfo() << "Screenshot saved to" << screenshotPath
                                << "size" << image.size();
                        app.exit(0);
                    });
                    QTimer::singleShot(5000, &app, [&app, finished]() {
                        if (!*finished) {
                            *finished = true;
                            qCritical() << "Screenshot failed: grabToImage timeout";
                            app.exit(3);
                        }
                    });
                };
                // Only the opt-in live screenshot waits for the SAME
                // authoritative sample that actual runtime bindings consume.
                // A TCP connection alone is insufficient: the adapter becomes
                // Connected only after all four SUBACKs, and we then require
                // an observed, fresh sample whose provenance is "mqtt".
                const auto captureWhenReady =
                    [rootObject, proveLiveGui, screenshotLiveTag, screenshotLiveValue,
                     screenshotLiveTimeoutMs, mqttDataBridge, runtimeDataBridge,
                     captureFunc, &app]() {
                    if (!proveLiveGui) {
                        captureFunc();
                        return;
                    }
                    auto *poll = new QTimer(&app);
                    poll->setInterval(100);
                    QObject::connect(poll, &QTimer::timeout, &app,
                        [poll, rootObject, mqttDataBridge, runtimeDataBridge, screenshotLiveTag,
                         screenshotLiveValue, captureFunc, &app]() {
                            if (!mqttDataBridge->isConnected())
                                return;
                            const QVariantMap info =
                                runtimeDataBridge->getTagInfo(screenshotLiveTag);
                            bool numeric = false;
                            const double actual =
                                runtimeDataBridge->getTagValue(screenshotLiveTag).toDouble(&numeric);
                            const bool isLive =
                                info.value(QStringLiteral("observation")).toString()
                                    == QStringLiteral("observed")
                                && info.value(QStringLiteral("freshness")).toString()
                                    == QStringLiteral("fresh")
                                && info.value(QStringLiteral("source")).toString()
                                    == QStringLiteral("mqtt");
                            if (!isLive || !numeric || !std::isfinite(actual)
                                || std::abs(actual - screenshotLiveValue) > 1e-6)
                                return;
                            // A sample in the canonical store proves transport,
                            // not the user-visible Qt Quick view. The current
                            // page must have an instantiated binding updated
                            // for the identical observed sample sequence.
                            QObject *scene = rootObject->findChild<QObject*>(
                                QStringLiteral("runtimeScene"));
                            QVariant rendered;
                            const bool invoked = scene && QMetaObject::invokeMethod(
                                scene, "renderedLiveTagMatches",
                                Q_RETURN_ARG(QVariant, rendered),
                                Q_ARG(QVariant, QVariant(screenshotLiveTag)),
                                Q_ARG(QVariant, QVariant(screenshotLiveValue)),
                                Q_ARG(QVariant, info.value(QStringLiteral("sequence"))));
                            if (!invoked || !rendered.toBool())
                                return;
                            poll->stop();
                            qInfo().noquote()
                                << QStringLiteral("LIVE_GUI_PROOF_READY tag=%1 value=%2 "
                                                  "source=mqtt freshness=fresh "
                                                  "connected=true renderedBinding=true")
                                       .arg(screenshotLiveTag).arg(actual);
                            // Give Qt Quick bindings one render-frame opportunity
                            // after authoritative acceptance; no fabricated data.
                            QTimer::singleShot(250, &app, captureFunc);
                            // Poll is parented to QGuiApplication. Keep it
                            // alive until process exit because the independent
                            // deadline callback still holds its pointer.
                        });
                    QTimer::singleShot(screenshotLiveTimeoutMs, &app,
                        [poll, mqttDataBridge, screenshotLiveTag, &app]() {
                            if (!poll->isActive())
                                return;
                            poll->stop();
                            qCritical() << "LIVE_GUI_PROOF_TIMEOUT: no verified fresh MQTT "
                                           "sample on a rendered binding"
                                        << "tag" << screenshotLiveTag
                                        << "subscribedConnection" << mqttDataBridge->isConnected();
                            app.exit(3);
                        });
                    poll->start();
                };
                qInfo() << "Screenshot requested after" << delayMs << "ms";
                if (!screenshotPage.isEmpty()) {
                    QTimer::singleShot(delayMs, &app,
                        [rootObject, screenshotPage, captureWhenReady, &app]() {
                            QObject *scene = rootObject->findChild<QObject*>(
                                QStringLiteral("runtimeScene"));
                            QVariant selected;
                            const bool invoked = scene && QMetaObject::invokeMethod(
                                scene, "selectPage",
                                Q_RETURN_ARG(QVariant, selected),
                                Q_ARG(QVariant, QVariant(screenshotPage)));
                            const QString actualPage = scene
                                ? scene->property("selectedPageId").toString()
                                : QString();
                            const QString displayedPage = scene
                                ? scene->property("currentPageId").toString()
                                : QString();
                            if (!invoked || !selected.toBool()
                                || actualPage != screenshotPage
                                || displayedPage != screenshotPage) {
                                qCritical() << "Screenshot failed: Runtime page not selected/rendered"
                                            << "requested" << screenshotPage
                                            << "selected" << actualPage;
                                app.exit(3);
                                return;
                            }
                            QTimer::singleShot(500, &app, captureWhenReady);
                        });
                } else {
                    QTimer::singleShot(delayMs, &app, captureWhenReady);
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
    
    qInfo() << "Huayan Runtime started successfully from" << url;
    return app.exec();
}

// ── --datasource headless CLI mode ──────────────────────────────

static int runDatasourceCli(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    // #2291：应用身份收敛（去退役前缀 SCADA），与本 PR 对 Designer/Runtime 两个 GUI 入口
    // 采用的变换一致。该模式下不使用应用名派生路径（无 QStandardPaths/QSettings 依赖），
    // 因此改名只影响显示/日志标识。
    // #2825 ④（裁定 D23=C / D24）：本文件上方的 QML 模块 URI 已由旧名（唯一带 SCADA 前缀者，
    // 且仓内零消费者）收敛为 `Huayan.TagService`，与 `Huayan.DesignSystem` / `Huayan.Online` 的
    // `Huayan.<域>` 惯例一致；旧名回流由 cmake/scripts/tests/test_qml_module_uri.cmake 门禁拦截。
    app.setApplicationName("Huayan Datasource CLI");
    app.setApplicationVersion(QStringLiteral(HUAYAN_PRODUCT_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Huayan Datasource CLI --datasource headless mode"));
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

    // Load project —— #983：与 GUI 路径共用同一个 canonical-only 加载入口，
    // 不存在 legacy fallback；失败按稳定状态 fail-closed 并返回稳定退出码。
    const auto load = huayan::runtime::loadRuntimeProjectFromCanonicalPath(
        filesystemPathFromQString(projectPath));
    for (const std::string &line : huayan::runtime::runtimeProjectLoadLogLines(load)) {
        qInfo().noquote() << QString::fromStdString(line);
    }
    if (!load.ok()) {
        qCritical().noquote()
            << QStringLiteral("Datasource CLI refuses to run non-canonical project: state=%1 detail=%2")
                   .arg(QString::fromUtf8(huayan::runtime::runtimeProjectLoadStateToken(load.state)),
                        QString::fromStdString(load.detail));
        return huayan::runtime::runtimeProjectLoadExitCode(load);
    }
    const auto dsNodes =
        huayan::infrastructure::engineering::extractDataSources(load.document);
    if (dsNodes.empty()) {
        qWarning().noquote() << "No data sources found in project — nothing to do.";
        return 0;
    }

    // Create tag service backed by the canonical TagRegistry (anti-corruption adapter)
    QString tagError;
    huayan::runtime::session::RuntimeSession session;
    ITagService *tagService = new TagServiceAdapter(session.tagRegistry(), session.tagRegistry(), &app);

    // Create bridge and DataSourceManager
    auto *bridge = new RuntimeDataBridge(tagService, &app);
    auto *dsManager = new DataSourceManager(bridge, &app);

    if (!dsManager->loadFromNodes(dsNodes)) {
        qCritical().noquote() << "Failed to load data sources from project";
        return 1;
    }

    qInfo().noquote() << "Loaded" << dsNodes.size() << "data source(s). Starting...";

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
