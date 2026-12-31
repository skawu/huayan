#include <QCoreApplication>
#include <QCommandLineOption>
#include <QDateTime>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QScreen>
#include <QRect>
#include <QTranslator>
#include <QDebug>
#include <QIcon>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QFontDatabase>
#include <QFont>
#include <QQmlApplicationEngine>
#include "hylocaldiagnosticmodel.h"
#include "hystartuptrace.h"
#include "hydesignerappearance.h"
#include <QQmlError>
#include <QQmlContext>
#include <QTimer>
#include <QTextStream>
#include <QVariantList>
#include <QJsonDocument>
#include <QJsonObject>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QtGui/QWindow>
#include <memory>
#include <QSurfaceFormat>
#include <QColorSpace>
#include <QQuickStyle>

#include "core/services/itagservice.h"
#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "core/widgets/widgetfactory.h"
#include "core/metadata/componentmetadata.h"
#include "core/widgets/widgetmetaregistry.h"
#include "core/diagnostics/startup_diagnostics.h"
#include "projectdocumentcontroller.h"
#include "runtimepackageexporter.h"
#include "editor/DeviceModelEditorController.h"
#include "canvas/CanvasController.h"
#include "online/MqttConnectionManager.h"
#include "online/OnlineConfigManager.h"

// #1177 工作台：welcome「样例」安全复制只读安装样例到用户可写工程目录；用户对副本编辑保存，
// 绝不写回安装文件（避免覆盖只应作为只读模板的原始样例，保证安装样例 SHA 不变）。
class SampleHelper : public QObject {
    Q_OBJECT
public:
    explicit SampleHelper(QObject *parent = nullptr) : QObject(parent) {}
    Q_INVOKABLE QString ensureUserCopy(const QString &installPath) const {
        if (installPath.isEmpty() || !QFile::exists(installPath)) return QString();
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                            + QStringLiteral("/Huayan/projects");
        QDir().mkpath(dir);
        const QString fileName = QFileInfo(installPath).fileName();
        const QString userCopy = dir + QLatin1Char('/') + fileName;
        if (!QFile::exists(userCopy)) {
            if (!QFile::copy(installPath, userCopy)) return QString();
        }
        return userCopy;
    }
};

// CLI --open-page 的外部旧值（P01–P23）只在 DesignerIntents.js 单点归一化。
// C++ 不复制别名表：需要语义键时调用 Shell 暴露的 normalizePageId 代理，
// 否则会形成第二份事实源（与 AGENTS.md 路由语义键规则冲突）。
static QString normalizedPageId(QObject *shell, const QString &value)
{
    QVariant out(value);
    if (shell) {
        // QML 函数是动态类型：用 QVariant 往返，避免 QString 返回签名不匹配
        // 导致 invokeMethod 静默失败、把旧编号原样带到截图断言。
        if (QMetaObject::invokeMethod(shell, "normalizePageId", Q_RETURN_ARG(QVariant, out),
                                      Q_ARG(QVariant, QVariant(value)))) {
            const QString normalized = out.toString();
            if (!normalized.isEmpty()) return normalized;
        }
    }
    return value;
}

int main(int argc, char *argv[]) {
    HyStartupTrace startupTrace;
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    // #1177 组态编辑：NativeStyle 会忽略应用自定义的 control background，导致检查器的
    // TextField/SpinBox 边框不渲染、属性编辑器看起来像残缺方框、难以点击输入。
    // 固定为 Basic 风格（纯 QML 实现），使 DesignSystem 令牌真实生效、输入控件可见可用。
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    // #1177 P0（状态 OPEN / GUI NOT VERIFIED）：针对 Human 在真实 Windows 桌面遇到的
    // Qt6Cored.dll 6.8.3 / QtCore qlist.h:651 / ASSERT "!isEmpty()" 的**假设性缓解**。
    // 目前既没有原事故的符号化调用栈，也没有同一图形环境下的复现/复验对照；
    // 无法证明本设置与该断言存在因果关系。QSurfaceFormat::setColorSpace 按 Qt 文档
    // 只是向平台请求首选色彩空间，平台可忽略；在强制 QSG Software 渲染下是否改变
    // 断言路径同样未经验证。此处仅保留该候选设置供真机 A/B 复验，不禁用断言、
    // 不改写 Qt、不据此宣称 P0 已修复。
    {
        QSurfaceFormat fmt = QSurfaceFormat::defaultFormat();
        fmt.setColorSpace(QColorSpace(QColorSpace::SRgb));
        QSurfaceFormat::setDefaultFormat(fmt);
    }
    QGuiApplication app(argc, argv);

    // i18n 样板：HUAYAN_LANG 显式指定时装载应用自带的 .qm（不猜测系统语言）。
    // 只有工程改动过的文案进入 huayan_designer_zh.qm；缺省中文为源语言，无需翻译。
    {
        const QByteArray requested = qgetenv("HUAYAN_LANG");
        if (!requested.isEmpty()) {
            const QString locale = QString::fromLatin1(requested.constData());
            const QDir exeDir(QCoreApplication::applicationDirPath());
            const QString qm = exeDir.filePath(QStringLiteral("translations/huayan_designer_%1.qm")).arg(locale);
            if (QFile::exists(qm)) {
                auto *translator = new QTranslator(&app);
                if (translator->load(qm)) {
                    app.installTranslator(translator);
                    qInfo() << "Designer translator loaded:" << qm;
                } else {
                    qWarning() << "Designer translator failed to load:" << qm;
                    delete translator;
                }
            } else {
                qWarning() << "Designer translator file missing:" << qm;
            }
        }
    }

    // Portable Windows deployment must validate against schemas shipped NEXT TO
    // HuayanDesigner.exe, not only the absolute build-machine CMAKE_SOURCE_DIR.
    // Respect an explicit operator-selected schema root, otherwise prefer the
    // bundled immutable reference schema; the release gate still fails closed
    // when the schema is missing or invalid.
    if (qEnvironmentVariableIsEmpty("HUAYAN_SCHEMA_DIR")) {
        // CMake install places executables in <prefix>/bin and canonical
        // schemas in <prefix>/schemas. Also accept bin/schemas for standalone
        // developer bundles; never guess that an absent schema is valid.
        const QDir executableDir(QCoreApplication::applicationDirPath());
        const QStringList candidates = {
            executableDir.filePath(QStringLiteral("../schemas")),
            executableDir.filePath(QStringLiteral("schemas"))
        };
        for (const QString &candidate : candidates) {
            const QString schemaDir = QDir::cleanPath(candidate);
            if (QFileInfo::exists(QDir(schemaDir).filePath(
                    QStringLiteral("project-document.schema.json")))) {
                qputenv("HUAYAN_SCHEMA_DIR", QDir::toNativeSeparators(schemaDir).toUtf8());
                break;
            }
        }
    }

    const bool startupTraceOpened = startupTrace.open();
    const QString startupLogPath = startupTrace.path();
    auto appendStartupLog = [&startupTrace](const QString &message) {
        startupTrace.append(message);
    };
    if (startupTraceOpened) {
        qInfo() << "Designer startup log:" << startupLogPath;
        appendStartupLog(QStringLiteral("designer startup"));
        installStartupCrashDiagnostics(startupLogPath);
    } else {
        qWarning() << "Designer startup log unavailable (isolated trace creation failed)";
    }

    // #3102 视觉证据：offscreen 平台在 Windows 上不会自动回退到系统 CJK 字体，
    // 导致真实 Qt 帧里的中文全部是方框。只在证据模式（QT_QPA_PLATFORM=offscreen）
    // 显式装载系统 Microsoft YaHei，并把默认 UI 字体设为它；不改变正常桌面启动。
    if (QString::fromLocal8Bit(qgetenv("QT_QPA_PLATFORM")) == QStringLiteral("offscreen")) {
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

    app.setApplicationName("Huayan Designer");
    app.setApplicationVersion(QStringLiteral(HUAYAN_PRODUCT_VERSION));
    app.setOrganizationName("Huayan Software");
    // #1177 展示闭环：使用随产品编译的多尺寸 ICO（资源 + RC 嵌入），保证标题栏/任务栏/EXE/快捷方式一致，
    // 不再引用不存在的 SVG 导致系统随机图标。
    app.setWindowIcon(QIcon(QStringLiteral(":/huayan-designer.ico")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Huayan Designer"));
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
        QStringList() << QStringLiteral("automation-open"),
        QStringLiteral("Automation-only: open a project document from the given file path."),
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
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-binding-source-path"),
        QStringLiteral("Automation-only: sourcePath used together with --automation-binding-property."),
        QStringLiteral("sourcePath"),
        QStringLiteral("value")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-action-trigger"),
        QStringLiteral("Automation-only: add an action bound to the given signal trigger."),
        QStringLiteral("trigger")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-action-type"),
        QStringLiteral("Automation-only: action type used together with --automation-action-trigger."),
        QStringLiteral("type")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-action-target"),
        QStringLiteral("Automation-only: target widget id used by the injected automation action."),
        QStringLiteral("target")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-action-property"),
        QStringLiteral("Automation-only: target property used by the injected automation action."),
        QStringLiteral("property")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("automation-action-value"),
        QStringLiteral("Automation-only: literal value used by the injected automation action."),
        QStringLiteral("value")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("screenshot-path"),
        QStringLiteral("Save a screenshot of the window after loading, then exit."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("screenshot-delay-ms"),
        QStringLiteral("Milliseconds to wait before taking screenshot (default: 500)."),
        QStringLiteral("ms"),
        QStringLiteral("500")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("open"),
        QStringLiteral("Open the given project document (.hy) in the Designer on startup "
                      "(e.g. a reference sample). Serves the 'open reference pump' step."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("export-runtime-package"),
        QStringLiteral("Export a compatibility trial JSON package for the given project, then exit. "
                      "Not a formal RuntimePackage release or activation. Requires --open."),
        QStringLiteral("file")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("open-page"),
        QStringLiteral("Open the given workspace page (e.g. welcome..publish) on startup. "
                      "Evidence-capture aid: routes the shell to a specific page before a "
                      "--screenshot-path grab. Hidden, no product behavior change."),
        QStringLiteral("page")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("open-sample"),
        QStringLiteral("Open the bundled reference-pump project via the same safe user-copy "
                      "path as the welcome '样例' button (copies the read-only install sample to a "
                      "user-writable project dir, then opens the copy). Evidence-capture aid for "
                      "verifying the sample-open flow headlessly. Hidden, no product behavior change."),
        QStringLiteral("bool"),
        QStringLiteral("true")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("geometry"),
        QStringLiteral("Set window geometry WxH (e.g. 1280x720) for low-resolution evidence "
                      "capture. Hidden, no product behavior change."),
        QStringLiteral("WxH")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("scroll-settings-y"),
        QStringLiteral("Evidence-capture aid: scroll the projectSettings settings page by the given pixels "
                      "before the screenshot, to prove small-screen content is reachable. "
                      "Hidden, no product behavior change."),
        QStringLiteral("px"),
        QStringLiteral("0")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("select-widget"),
        QStringLiteral("Select the given widget id on the canvas canvas at startup (mirrors a real "
                      "mouse click). Evidence-capture aid to show the populated right-side inspector "
                      "in a screenshot. Hidden, no product behavior change."),
        QStringLiteral("id")
    ));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("run-validation"),
        QStringLiteral("Run the production validation command after project load so the validation "
                       "problem center shows real graded results in an evidence screenshot. "
                       "Hidden, no product behavior change.")
    ));
    parser.process(app);

    // #1020：Designer 的 tag 后端收敛到 canonical 层——canonical store +
    // TagServiceAdapter(与 Runtime 相同的单一 ITagService 实现,取代已退役的
    // TagServiceFactory/MockTagService/StaticTagService)。
    //   * --tag-backend static：经 TagServiceAdapter::loadFromFile 灌入 canonical store;
    //   * --tag-backend mock / 未选择 / 不支持：回退 mock 兜底(与 legacy
    //     MockTagService 相同的 5 个 demo tag,保持 Designer 画布演示行为不变)。
    QString tagServiceError;
    auto tagStore = std::make_unique<huayan::tagstore::InMemoryTagStore>();
    std::unique_ptr<ITagService> tagService;
    const QString normalizedBackend =
        parser.value(QStringLiteral("tag-backend")).trimmed().toLower();

    if (normalizedBackend.isEmpty()) {
        tagServiceError = QStringLiteral(
            "Tag backend is not selected. Mock data is never selected implicitly; "
            "use --tag-backend mock only for an explicit simulation run.");
    } else if (normalizedBackend == QStringLiteral("static")) {
        const QString tagFile = parser.value(QStringLiteral("tag-file"));
        if (tagFile.isEmpty()) {
            tagServiceError = QStringLiteral("Static tag backend requires a --tag-file path.");
        } else {
            auto *adapter = new TagServiceAdapter(*tagStore, *tagStore, &app);
            if (adapter->loadFromFile(tagFile, &tagServiceError)) {
                tagService.reset(adapter);
            } else {
                delete adapter;
            }
        }
    } else if (normalizedBackend != QStringLiteral("mock")) {
        tagServiceError = QString("Unsupported tag backend: %1").arg(normalizedBackend);
    }

    if (!tagService) {
        if (!tagServiceError.isEmpty()) {
            qWarning() << "Failed to create requested tag backend:" << tagServiceError;
            qWarning() << "Falling back to mock tag backend.";
        }
        // canonical mock 兜底:与 legacy MockTagService 构造时相同的 5 个 demo tag。
        auto *adapter = new TagServiceAdapter(*tagStore, *tagStore, &app);
        adapter->registerTag(QStringLiteral("temperature"), QStringLiteral("double"));
        adapter->registerTag(QStringLiteral("pressure"), QStringLiteral("double"));
        adapter->registerTag(QStringLiteral("flow_rate"), QStringLiteral("double"));
        adapter->registerTag(QStringLiteral("motor_status"), QStringLiteral("string"));
        adapter->registerTag(QStringLiteral("valve_position"), QStringLiteral("int"));
        tagService.reset(adapter);
    }

    // #1020：legacy MockTagService/StaticTagService 的 QML 类型注册已随 legacy 类
    // 退役移除——Designer QML 仅经上下文属性 "tagManager" 消费 ITagService。

    // ADR-HY-001: JSON 资产作为单一真源，启动时加载并覆盖 C++ 内置组件注册
    ComponentMetadataRegistry::loadBuiltinAssetCatalog();
    WidgetMetaRegistry::loadBuiltinAssetCatalog();

    WidgetFactory widgetFactory(&app);
    ProjectDocumentController projectDocumentController(&app);
    DeviceModelEditorController deviceModelEditorController(&app);
    CanvasController fbCanvasController(&app);

    // #1177：从已打开工程导出兼容试验 JSON 包，不是正式发布。
    // modelBundleJson 承载冻结的 canonical 工程文档（与 .hy 同结构），供 Runtime --package 经同一
    // canonical 摄取链消费。用 QJsonDocument 序列化（UTF-8，无 BOM，Qt 原生往返一致）。
    if (parser.isSet(QStringLiteral("export-runtime-package"))) {
        const QString outPath = parser.value(QStringLiteral("export-runtime-package"));
        const QString sourcePath = parser.value(QStringLiteral("open"));
        if (sourcePath.isEmpty()) {
            qCritical() << "--export-runtime-package requires --open <project .hy>";
            return 1;
        }
        const QVariantMap document = projectDocumentController.loadProject(sourcePath);
        const QVariantMap project = document.value(QStringLiteral("project")).toMap();
        if (!project.contains(QStringLiteral("schemaVersion"))) {
            qCritical() << "Export failed to load project:" << projectDocumentController.lastError();
            return 1;
        }
        const QVariantMap pr = projectDocumentController.exportRuntimePackage(sourcePath, outPath);
        if (!pr.value(QStringLiteral("ok")).toBool()) {
            qCritical().noquote() << QStringLiteral("Export failed: ") << pr.value(QStringLiteral("error")).toString();
            return 1;
        }
        qInfo().noquote() << QStringLiteral("Trial package exported to %1 (bytes=%2, contentHash=%3)")
                                 .arg(outPath).arg(pr.value(QStringLiteral("size")).toLongLong())
                                 .arg(pr.value(QStringLiteral("contentHash")).toString());
        appendStartupLog(QStringLiteral("export-runtime-package ok: ") + outPath);
        return 0;
    }

    if (parser.isSet(QStringLiteral("automation-save"))) {
        const QString savePath = parser.value(QStringLiteral("automation-save"));
        const QString openPath = parser.value(QStringLiteral("automation-open"));
        const QString templateKey = parser.value(QStringLiteral("automation-template"));
        const QString componentKind = parser.value(QStringLiteral("automation-component"));
        const QString fieldName = parser.value(QStringLiteral("automation-field"));
        const QString fieldValue = parser.value(QStringLiteral("automation-value"));
        const QString bindingProperty = parser.value(QStringLiteral("automation-binding-property"));
        const QString bindingTag = parser.value(QStringLiteral("automation-binding-tag"));
        const QString bindingSourcePath = parser.value(QStringLiteral("automation-binding-source-path"));
        const QString actionTrigger = parser.value(QStringLiteral("automation-action-trigger"));
        const QString actionType = parser.value(QStringLiteral("automation-action-type"));
        const QString actionTarget = parser.value(QStringLiteral("automation-action-target"));
        const QString actionProperty = parser.value(QStringLiteral("automation-action-property"));
        const QString actionValue = parser.value(QStringLiteral("automation-action-value"));

        if (!openPath.isEmpty()) {
            const QVariantMap openedDocument = projectDocumentController.loadProject(openPath);
            const QVariantMap openedProject = openedDocument.value(QStringLiteral("project")).toMap();
            if (!openedProject.contains(QStringLiteral("schemaVersion"))) {
                appendStartupLog(QStringLiteral("Automation open failed: ") + projectDocumentController.lastError());
                qCritical() << "Automation open failed:" << projectDocumentController.lastError();
                return 1;
            }

            if (!projectDocumentController.saveProject(savePath, openedDocument)) {
                appendStartupLog(QStringLiteral("Automation save failed: ") + projectDocumentController.lastError());
                qCritical() << "Automation save failed:" << projectDocumentController.lastError();
                return 1;
            }

            appendStartupLog(QStringLiteral("Automation open/save completed from ") + openPath
                            + QStringLiteral(" to ") + savePath);
            qInfo() << "Automation open/save completed from" << openPath << "to" << savePath;
            return 0;
        }

        QVariantMap metadata = projectDocumentController.componentMetadataFor(componentKind);
        QVariantMap defaultProperties = metadata.value(QStringLiteral("defaultProperties")).toMap();
        QVariantMap bindableProperties = metadata.value(QStringLiteral("bindableProperties")).toMap();

        QVariantMap itemProperties = defaultProperties;
        if (!fieldName.isEmpty()) {
            itemProperties.insert(fieldName, fieldValue);
        }

        QVariantMap weakBindings;
        QVariantList bindingModels;
        QVariantList projectTags;
        if (!bindingProperty.isEmpty() && !bindingTag.isEmpty()) {
            QString valueType = bindableProperties.value(bindingProperty).toString();
            if (valueType == QStringLiteral("tag") || valueType.isEmpty()) {
                valueType = QStringLiteral("string");
            }

            QVariantMap weakBinding;
            weakBinding.insert(QStringLiteral("tag"), bindingTag);
            weakBinding.insert(QStringLiteral("sourcePath"), bindingSourcePath.isEmpty() ? QStringLiteral("value") : bindingSourcePath);
            weakBinding.insert(QStringLiteral("valueType"), valueType);
            weakBindings.insert(bindingProperty, weakBinding);

            QVariantMap bindingModel;
            bindingModel.insert(QStringLiteral("id"), componentKind.toLower() + QStringLiteral("-binding-") + bindingProperty);
            bindingModel.insert(QStringLiteral("sourceType"), QStringLiteral("tag"));
            bindingModel.insert(QStringLiteral("sourceRef"), bindingTag);
            bindingModel.insert(QStringLiteral("sourcePath"), bindingSourcePath.isEmpty() ? QStringLiteral("value") : bindingSourcePath);
            bindingModel.insert(QStringLiteral("targetProperty"), bindingProperty);
            bindingModel.insert(QStringLiteral("transformExpression"), QStringLiteral(""));
            bindingModel.insert(QStringLiteral("enabled"), true);
            QVariantMap bindingOptions;
            bindingOptions.insert(QStringLiteral("valueType"), valueType);
            bindingModel.insert(QStringLiteral("options"), bindingOptions);
            bindingModels.append(bindingModel);

            QVariantMap tagModel;
            tagModel.insert(QStringLiteral("name"), bindingTag);
            tagModel.insert(QStringLiteral("dataType"), valueType == QStringLiteral("number") ? QStringLiteral("double") : valueType);
            if (valueType == QStringLiteral("number") || valueType == QStringLiteral("double")) {
                tagModel.insert(QStringLiteral("value"), 42.5);
            } else if (valueType == QStringLiteral("bool")) {
                tagModel.insert(QStringLiteral("value"), true);
            } else {
                tagModel.insert(QStringLiteral("value"), QStringLiteral("联动中"));
            }
            tagModel.insert(QStringLiteral("description"), QStringLiteral("自动化样例标签"));
            tagModel.insert(QStringLiteral("isValid"), true);
            projectTags.append(tagModel);
        }

        QVariantMap weakActions;
        QVariantList actionModels;
        if (!actionTrigger.isEmpty() && !actionType.isEmpty()) {
            QVariantMap weakAction;
            weakAction.insert(QStringLiteral("type"), actionType);
            if (!actionTarget.isEmpty()) {
                weakAction.insert(QStringLiteral("targetId"), actionTarget);
            }
            if (!actionProperty.isEmpty()) {
                weakAction.insert(QStringLiteral("property"), actionProperty);
            }
            if (!actionValue.isEmpty()) {
                weakAction.insert(QStringLiteral("value"), actionValue);
            }
            weakActions.insert(actionTrigger, weakAction);

            QVariantMap actionModel;
            actionModel.insert(QStringLiteral("id"), componentKind.toLower() + QStringLiteral("-action-") + actionTrigger);
            actionModel.insert(QStringLiteral("type"), actionType);
            actionModel.insert(QStringLiteral("title"), actionTrigger);
            actionModel.insert(QStringLiteral("trigger"), actionTrigger);
            actionModel.insert(QStringLiteral("enabled"), true);
            QVariantMap parameters;
            if (!actionTarget.isEmpty()) {
                parameters.insert(QStringLiteral("targetId"), actionTarget);
            }
            if (!actionProperty.isEmpty()) {
                parameters.insert(QStringLiteral("property"), actionProperty);
            }
            if (!actionValue.isEmpty()) {
                parameters.insert(QStringLiteral("value"), actionValue);
            }
            actionModel.insert(QStringLiteral("parameters"), parameters);
            actionModels.append(actionModel);
        }

        QVariantMap item;
        item.insert(QStringLiteral("id"), QStringLiteral("auto-widget-1"));
        item.insert(QStringLiteral("type"), componentKind);
        item.insert(QStringLiteral("x"), 160);
        item.insert(QStringLiteral("y"), 120);
        item.insert(QStringLiteral("width"), componentKind.contains(QStringLiteral("Video")) ? 420 : 260);
        item.insert(QStringLiteral("height"), componentKind.contains(QStringLiteral("Video")) ? 288 : 120);
        item.insert(QStringLiteral("zIndex"), 0);
        item.insert(QStringLiteral("visible"), true);
        item.insert(QStringLiteral("properties"), itemProperties);
        item.insert(QStringLiteral("bindings"), weakBindings);
        item.insert(QStringLiteral("bindingModels"), bindingModels);
        item.insert(QStringLiteral("actions"), weakActions);
        item.insert(QStringLiteral("actionModels"), actionModels);

        QVariantList items;
        if (!componentKind.isEmpty()) {
            items.append(item);
        }

        QVariantMap page;
        page.insert(QStringLiteral("id"), QStringLiteral("page-1"));
        page.insert(QStringLiteral("title"), QStringLiteral("自动化样例页"));
        page.insert(QStringLiteral("templateType"), templateKey.isEmpty() ? QStringLiteral("video-p0") : templateKey);
        page.insert(QStringLiteral("width"), 1920);
        page.insert(QStringLiteral("height"), 1080);
        QVariantMap background;
        background.insert(QStringLiteral("color"), QStringLiteral("#08111b"));
        page.insert(QStringLiteral("background"), background);
        page.insert(QStringLiteral("items"), items);

        QVariantList pages;
        pages.append(page);

        QVariantMap project;
        project.insert(QStringLiteral("projectId"), QStringLiteral("automation-mvp-sample"));
        project.insert(QStringLiteral("name"), QStringLiteral("自动化 MVP 样例"));
        project.insert(QStringLiteral("entryPageId"), QStringLiteral("page-1"));
        project.insert(QStringLiteral("schemaVersion"), QStringLiteral("1.0.0"));
        QVariantMap designResolution;
        designResolution.insert(QStringLiteral("width"), 1920);
        designResolution.insert(QStringLiteral("height"), 1080);
        project.insert(QStringLiteral("designResolution"), designResolution);
        QVariantMap theme;
        theme.insert(QStringLiteral("designerTarget"), QStringLiteral("Designer"));
        theme.insert(QStringLiteral("designerThemeIndex"), 0);
        project.insert(QStringLiteral("theme"), theme);
        project.insert(QStringLiteral("tags"), projectTags);
        project.insert(QStringLiteral("pages"), pages);

        QVariantMap document;
        document.insert(QStringLiteral("documentVersion"), QStringLiteral("1.0.0"));
        document.insert(QStringLiteral("documentType"), QStringLiteral("huayan-project"));
        document.insert(QStringLiteral("storageFormat"), QStringLiteral("json"));
        QVariantMap documentMetadata;
        documentMetadata.insert(QStringLiteral("sample"), QStringLiteral("designer-automation"));
        document.insert(QStringLiteral("metadata"), documentMetadata);
        document.insert(QStringLiteral("project"), project);

        if (!projectDocumentController.saveProject(savePath, document)) {
            qCritical() << "Automation save failed:" << projectDocumentController.lastError();
            return 1;
        }

        qInfo() << "Automation sample saved to" << savePath;
        return 0;
    }

    HyLocalDiagnosticModel localDiagnosticModel(&app);
    HyDesignerAppearance designerAppearance(app);
    qInfo() << "Designer application appearance:" << designerAppearance.desired()
            << designerAppearance.effective() << "font scale" << designerAppearance.textScale();
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("designerAppearance", &designerAppearance);
    engine.rootContext()->setContextProperty("localDiagnosticModel", &localDiagnosticModel);
    QVariantMap designerAutomation;
    if (parser.isSet(QStringLiteral("automation-save"))) {
        designerAutomation.insert(QStringLiteral("savePath"), parser.value(QStringLiteral("automation-save")));
        designerAutomation.insert(QStringLiteral("templateKey"), parser.value(QStringLiteral("automation-template")));
        designerAutomation.insert(QStringLiteral("componentKind"), parser.value(QStringLiteral("automation-component")));
        designerAutomation.insert(QStringLiteral("fieldName"), parser.value(QStringLiteral("automation-field")));
        designerAutomation.insert(QStringLiteral("fieldValue"), parser.value(QStringLiteral("automation-value")));
        designerAutomation.insert(QStringLiteral("bindingProperty"), parser.value(QStringLiteral("automation-binding-property")));
        designerAutomation.insert(QStringLiteral("bindingTag"), parser.value(QStringLiteral("automation-binding-tag")));
        designerAutomation.insert(QStringLiteral("bindingSourcePath"), parser.value(QStringLiteral("automation-binding-source-path")));
        designerAutomation.insert(QStringLiteral("actionTrigger"), parser.value(QStringLiteral("automation-action-trigger")));
        designerAutomation.insert(QStringLiteral("actionType"), parser.value(QStringLiteral("automation-action-type")));
        designerAutomation.insert(QStringLiteral("actionTarget"), parser.value(QStringLiteral("automation-action-target")));
        designerAutomation.insert(QStringLiteral("actionProperty"), parser.value(QStringLiteral("automation-action-property")));
        designerAutomation.insert(QStringLiteral("actionValue"), parser.value(QStringLiteral("automation-action-value")));
    }

    engine.rootContext()->setContextProperty("tagManager", tagService.get());
    engine.rootContext()->setContextProperty("widgetFactory", &widgetFactory);
    engine.rootContext()->setContextProperty("projectDocumentController", &projectDocumentController);
    engine.rootContext()->setContextProperty("deviceModelEditor", &deviceModelEditorController);
    engine.rootContext()->setContextProperty("fbCanvasController", &fbCanvasController);
    engine.rootContext()->setContextProperty("designerAutomation", designerAutomation);
    // #2727：产品版本唯一权威（构建期 HUAYAN_PRODUCT_VERSION）交给 QML，
    // 避免欢迎页保留与真实制品不符的硬编码版本字符串。
    engine.rootContext()->setContextProperty(
        "huayanProductVersion", QStringLiteral(HUAYAN_PRODUCT_VERSION));

    // ── Online mode C++ bridges ──
    MqttConnectionManager *mqttMgr = new MqttConnectionManager(&engine);
    OnlineConfigManager *onlineCfgMgr = new OnlineConfigManager(&engine);
    // wire MQTT messages to config manager
    QObject::connect(mqttMgr, &MqttConnectionManager::messageReceived,
                     onlineCfgMgr, &OnlineConfigManager::handleMqttMessage);
    qmlRegisterSingletonInstance("Huayan.Online", 1, 0, "MqttConnectionManager", mqttMgr);
    qmlRegisterSingletonInstance("Huayan.Online", 1, 0, "OnlineConfigManager", onlineCfgMgr);
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, &app, [&appendStartupLog](const QList<QQmlError> &warnings) {
        for (const QQmlError &warning : warnings) {
            appendStartupLog(QStringLiteral("qml warning: %1").arg(warning.toString()));
        }
    });

    const QString appDir = QCoreApplication::applicationDirPath();
    engine.addImportPath(appDir);
    engine.addImportPath(appDir + QStringLiteral("/qml"));
    engine.addImportPath(QDir(appDir).filePath(QStringLiteral("../qml")));
    // PRODUCTION QML AUTHORITY（TD-05 / #2717，HR-06 冻结）：Designer 唯一生产 QML 入口。
    //   HyDesignerApp.qml → DesignerShell.HyDesignerShell；
    //   HyDesignerWindow.qml（legacy-reference）与 HyPrototypeReviewApp.qml（prototype-review）
    //   已显式分类为 non-production，禁止在此加载为生产根。
#ifdef HUAYAN_DESIGNER_CANVAS_A0
    // A deliberately limited engineering candidate: one Controller, one shell.
    const QUrl url(QStringLiteral("qrc:/apps/designer/qml/shell/HyCanvasCenteredShell.qml"));
#else
    const QUrl url(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml"));
#endif
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url, &appendStartupLog](QObject *obj, const QUrl &objUrl) {
            QString msg = QStringLiteral("objectCreated: obj=%1 url=%2").arg(reinterpret_cast<quintptr>(obj), 0, 16).arg(objUrl.toString());
            appendStartupLog(msg);
            if (!obj && objUrl == url) {
                appendStartupLog(QStringLiteral("objectCreated failed for root url, collecting engine errors"));
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection
    );

    qInfo() << "Launching designer from" << url;
    qInfo() << "Application directory:" << QDir::toNativeSeparators(appDir);
    appendStartupLog(QStringLiteral("engine load begin: %1").arg(url.toString()));

    // #1177 B：随程序安装的只读参考工程。安装树为 bin/../examples，开发者构建树
    // （build/<preset>/bin）需逐级上溯到仓库根；逐级定位避免 dev 构建下 welcome「样例」
    // 与 projectNew 模板入口静默失效。样例原件只读，SampleHelper 一律复制为用户可写副本。
    const auto locateSample = [&appDir](const QString &fileName) -> QString {
        const QDir dir(appDir);
        const QString rel = QStringLiteral("examples/projects/") + fileName;
        for (int up = 0; up <= 5; ++up) {
            QString prefix;
            for (int i = 0; i < up; ++i)
                prefix += QStringLiteral("../");
            const QString candidate = QDir::cleanPath(dir.filePath(prefix + rel));
            if (QFile::exists(candidate))
                return candidate;
        }
        return QString();
    };
    const QString bundledSamplePath =
        locateSample(QStringLiteral("pump-station-monitoring-canonical.hy"));
    const QString tankSamplePath =
        locateSample(QStringLiteral("tank-level-monitoring-canonical.hy"));
    engine.rootContext()->setContextProperty(
        QStringLiteral("bundledSampleProjectPath"), bundledSamplePath);

    // projectNew 新建工程向导的模板源：仅暴露真实存在、随程序提供的只读样例，不凭空造模板。
    QStringList templatePaths;
    QStringList templateLabels;
    if (!bundledSamplePath.isEmpty()) {
        templatePaths << bundledSamplePath;
        templateLabels << QStringLiteral("泵站监控工程模板");
    }
    if (!tankSamplePath.isEmpty()) {
        templatePaths << tankSamplePath;
        templateLabels << QStringLiteral("储罐液位工程模板");
    }
    // 双泵工程包含真实工业对象类型/两实例/监控应用与独立测量连接，作为模型复用模板。
    const QString dualPumpPath =
        locateSample(QStringLiteral("dual-pump-monitoring-canonical.hy"));
    if (!dualPumpPath.isEmpty()) {
        templatePaths << dualPumpPath;
        templateLabels << QStringLiteral("双泵站监控模板（工业对象复用）");
    }
    engine.rootContext()->setContextProperty(QStringLiteral("bundledTemplatePaths"), templatePaths);
    engine.rootContext()->setContextProperty(QStringLiteral("bundledTemplateLabels"), templateLabels);
    qInfo() << "Bundled sample project:" << QDir::toNativeSeparators(bundledSamplePath)
            << "templates:" << templatePaths.size();

    // 样例安全副本助手：首次打开时把只读安装样例复制为用户副本，保存只写副本。
    SampleHelper sampleHelper;
    engine.rootContext()->setContextProperty(QStringLiteral("sampleHelper"), &sampleHelper);

    engine.rootContext()->setContextProperty(QStringLiteral("startupDiagnosticLogPath"), startupLogPath);
    engine.load(url);
    const bool productionRootLoaded = !engine.rootObjects().isEmpty();

    if (!productionRootLoaded) {
        appendStartupLog(QStringLiteral("engine root object empty"));
        qCritical() << "Failed to load designer UI:" << url;
        // fallback error page：主界面加载失败时展示兜底页并进入事件循环，
        // 与 runtime/main.cpp 一致（避免静默退出且无法提示用户）。
        const QUrl errorUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerErrorPage.qml"));
        engine.load(errorUrl);
        if (engine.rootObjects().isEmpty()) {
            appendStartupLog(QStringLiteral("error page also failed to load"));
            qCritical() << "Failed to load designer error page:" << errorUrl;
            return -1;
        }
        QObject *errorRoot = engine.rootObjects().constFirst();
        QWindow *errorWindow = qobject_cast<QWindow*>(errorRoot);
        if (errorWindow) {
            errorWindow->show();
            appendStartupLog(QStringLiteral("designer error page window shown"));
        }
        qInfo() << "Designer error page displayed, entering event loop";
    }

    // Ensure the window is visible
    if (engine.rootObjects().isEmpty()) {
        appendStartupLog(QStringLiteral("unexpected empty rootObjects at show step"));
        qCritical() << "Designer root object unexpectedly empty at show step";
        return -1;
    }
    QObject *rootObject = engine.rootObjects().constFirst();
    if (rootObject) {
        // Try to cast to QWindow and show it
        QWindow *window = qobject_cast<QWindow*>(rootObject);
        if (window) {
            // Screenshot mode may run on a developer's real Windows profile.
            // Hide the recent-project list in the *rendered* welcome page
            // without touching its stored project history. A genuine product
            // screenshot must not leak customer/user project identities.
            if (parser.isSet(QStringLiteral("screenshot-path"))) {
                if (!rootObject->setProperty("captureReviewMode", true)) {
                    qCritical() << "Screenshot failed: review privacy mode unavailable";
                    return 3;
                }
            }
            // The fallback error window is not evidence of a successful first
            // frame. Record the first observed normal root frame dispatch separately
            // from visibility and from actual user input response.
            if (auto *quickWindow = qobject_cast<QQuickWindow *>(window)) {
                if (productionRootLoaded) {
                    QObject::connect(quickWindow, &QQuickWindow::frameSwapped, &app,
                        [&startupTrace]() {
                            startupTrace.append(QStringLiteral("designer first observed frame swapped (GUI dispatch; input NOT VERIFIED)"));
                        }, Qt::ConnectionType(Qt::QueuedConnection | Qt::SingleShotConnection));
                }
            }
            window->show();
            appendStartupLog(QStringLiteral("designer window shown"));
            qInfo() << "Designer window shown successfully";

            // 证据采集辅助：将窗口设为指定几何尺寸（非最大化），用于低分辨率实跑截图。
            // 隐藏参数，不影响正常产品行为。
            if (parser.isSet(QStringLiteral("geometry"))) {
                const QStringList gparts =
                    parser.value(QStringLiteral("geometry")).split(QLatin1Char('x'));
                if (gparts.size() == 2) {
                    bool okW = false, okH = false;
                    const int gw = gparts.at(0).toInt(&okW);
                    const int gh = gparts.at(1).toInt(&okH);
                    if (okW && okH && gw > 0 && gh > 0) {
                        window->setVisibility(QWindow::Windowed);
                        // 取证几何允许低于设计稿最小尺寸：下限按请求与物理底线取较大值，
                        // 使 1280x720 物理屏 150% 等小逻辑工作区可被真实验证。
                        window->setMinimumSize(QSize(qMax(640, gw), qMax(480, gh)));
                        window->resize(gw, gh);
                        // QML 侧不再把 width/height 绑定为常量；这里同步逻辑尺寸，
                        // 使 root.width < 1500 的窄屏适配与原生窗口尺寸一致，顶栏不被裁切。
                        if (rootObject) {
                            rootObject->setProperty("width", gw);
                            rootObject->setProperty("height", gh);
                        }
                        appendStartupLog(QStringLiteral("window geometry set to %1x%2 (qml %3x%4)")
                                             .arg(gw).arg(gh)
                                             .arg(rootObject ? rootObject->property("width").toInt() : -1)
                                             .arg(rootObject ? rootObject->property("height").toInt() : -1));
                        qInfo() << "Window geometry set to" << gw << "x" << gh;
                    }
                }
            } else {
                // Keep the native frame inside the available logical work area.
                // The preferred design minimum is not a hard minimum on high-DPI/small displays.
                QScreen *screen = window->screen() ? window->screen() : QGuiApplication::primaryScreen();
                if (screen) {
                    const QRect avail = screen->availableGeometry();
                    window->setVisibility(QWindow::Windowed);
                    const auto frame = window->frameMargins();
                    const int frameW = qMax(0, frame.left()) + qMax(0, frame.right());
                    const int frameH = qMax(0, frame.top()) + qMax(0, frame.bottom());
                    const int maxW = qMax(1, avail.width() - frameW);
                    const int maxH = qMax(1, avail.height() - frameH);
                    const int minW = qMin(1280, maxW);
                    const int minH = qMin(720, maxH);
                    const int w = qMin(1920, qMax(minW, maxW - 64));
                    const int h = qMin(1080, qMax(minH, maxH - 64));
                    window->setMinimumSize(QSize(minW, minH));
                    window->resize(w, h);
                    if (rootObject) {
                        rootObject->setProperty("width", w);
                        rootObject->setProperty("height", h);
                    }
                    window->setFramePosition(QPoint(avail.x() + qMax(0, (avail.width() - w - frameW) / 2),
                                                    avail.y() + qMax(0, (avail.height() - h - frameH) / 2)));
                    appendStartupLog(QStringLiteral("default geometry adapted to available screen %1x%2 -> %3x%4")
                                         .arg(avail.width()).arg(avail.height()).arg(w).arg(h));
                    qInfo() << "Default window geometry adapted:" << w << "x" << h
                            << "from available" << avail.width() << "x" << avail.height();
                }
            }

            const QString screenshotPath = parser.value(QStringLiteral("screenshot-path"));
            if (!screenshotPath.isEmpty()) {
                QQuickWindow *qw = qobject_cast<QQuickWindow*>(window);
                if (qw) {
                    int delayMs = parser.value(QStringLiteral("screenshot-delay-ms")).toInt();
                    if (delayMs < 100) delayMs = 100;
                    qInfo() << "Screenshot will be taken after" << delayMs << "ms delay";
                    // A valid PNG on the WRONG page is not real product
                    // evidence. Assert the live QML state before the grab:
                    // page identity, authoritative project readiness, selected
                    // Inspector widget, and requested validation validation.
                    const QString expectedPage = normalizedPageId(
                        rootObject, parser.value(QStringLiteral("open-page")));
                    const QString expectedWidget = parser.value(QStringLiteral("select-widget"));
                    const bool requireProject = parser.isSet(QStringLiteral("open"))
                                             || parser.isSet(QStringLiteral("open-sample"));
                    const bool requireValidation = parser.isSet(QStringLiteral("run-validation"));
                    const int settingsScrollY = parser.value(QStringLiteral("scroll-settings-y")).toInt();
                    QTimer::singleShot(delayMs, qw,
                        [qw, rootObject, screenshotPath, expectedPage, expectedWidget,
                         requireProject, requireValidation, settingsScrollY, &app]() {
                        const QString actualPage =
                            rootObject->property("activePageId").toString();
                        if (!expectedPage.isEmpty() && actualPage != expectedPage) {
                            qCritical() << "Screenshot failed: wrong Designer page"
                                        << "expected" << expectedPage << "actual" << actualPage;
                            app.exit(3);
                            return;
                        }
                        if (requireProject) {
                            const QVariantMap project =
                                rootObject->property("currentProject").toMap();
                            if (!rootObject->property("projectReady").toBool()
                                || project.value(QStringLiteral("projectId")).toString().isEmpty()) {
                                qCritical() << "Screenshot failed: Designer project not ready";
                                app.exit(3);
                                return;
                            }
                        }
                        if (!expectedWidget.isEmpty()
                            && rootObject->property("selectedObjectId").toString() != expectedWidget) {
                            qCritical() << "Screenshot failed: Inspector selection missing"
                                        << expectedWidget;
                            app.exit(3);
                            return;
                        }
                        if (requireValidation
                            && !rootObject->property("validationRan").toBool()) {
                            qCritical() << "Screenshot failed: requested validation validation not completed";
                            app.exit(3);
                            return;
                        }
                        if (settingsScrollY > 0) {
                            QQuickItem *flick = rootObject->findChild<QQuickItem*>(
                                QStringLiteral("projectSettingsFlickable"));
                            if (!flick) {
                                qCritical() << "Screenshot failed: projectSettings scroll view not found";
                                app.exit(3);
                                return;
                            }
                            flick->setProperty("contentY", settingsScrollY);
                        }
                        // Actual Qt pixels are evidence only if the image was
                        // captured AND successfully written. Never exit 0 on a
                        // null grab, an unwritable path, or a stalled fallback.
                        const QImage image = qw->grabWindow();
                        if (!image.isNull()) {
                            if (image.save(screenshotPath)) {
                                qInfo() << "Screenshot saved to" << screenshotPath
                                        << "size" << image.size();
                                app.exit(0);
                            } else {
                                qCritical() << "Screenshot write failed:" << screenshotPath;
                                app.exit(3);
                            }
                            return;
                        }
                        qWarning() << "grabWindow() returned null; trying contentItem grab";
                        QQuickItem *item = qw->contentItem();
                        if (!item) {
                            qCritical() << "Screenshot failed: no contentItem";
                            app.exit(3);
                            return;
                        }
                        auto grabResult = item->grabToImage();
                        if (!grabResult) {
                            qCritical() << "Screenshot failed: grabToImage unavailable";
                            app.exit(3);
                            return;
                        }
                        // A failed/never-emitted ready signal must not make
                        // screenshot automation hang indefinitely.
                        auto completed = std::make_shared<bool>(false);
                        QObject::connect(grabResult.data(), &QQuickItemGrabResult::ready,
                            &app, [grabResult, screenshotPath, &app, completed]() {
                                *completed = true;
                                const QImage captured = grabResult->image();
                                if (captured.isNull() || !captured.save(screenshotPath)) {
                                    qCritical() << "Screenshot fallback capture/write failed:"
                                                << screenshotPath;
                                    app.exit(3);
                                    return;
                                }
                                qInfo() << "Screenshot fallback saved to" << screenshotPath
                                        << "size" << captured.size();
                                app.exit(0);
                            });
                        QTimer::singleShot(5000, &app, [&app, completed]() {
                            if (!*completed) {
                                qCritical() << "Screenshot fallback timed out";
                                app.exit(3);
                            }
                        });
                    });
                } else {
                    qCritical() << "Screenshot requested but Designer root is not a QQuickWindow";
                    appendStartupLog(QStringLiteral("screenshot failed: no QQuickWindow root"));
                    return 3;
                }
            }
        } else {
            // If not a QWindow, check if it has a 'show' method
            if (QMetaObject::invokeMethod(rootObject, "show")) {
                appendStartupLog(QStringLiteral("designer root object shown via invokeMethod"));
                qInfo() << "Designer window shown via show() method";
            } else {
                appendStartupLog(QStringLiteral("designer root object missing show method"));
                qInfo() << "Designer root object is not a window and has no show() method";
            }
        }
    }

    // #1177 ENG-P0：一键打开样例——`--open <file>` 在启动后把指定工程载入真实画布，
    // 服务 D0/D1「打开参考泵 .hy」第一步，便于人工/CI 一键加载（与欢迎页「打开」同源：
    // HyDesignerShell.openProjectAt）。
    if (parser.isSet(QStringLiteral("open"))) {
        const QString openPath =
            QFileInfo(parser.value(QStringLiteral("open"))).absoluteFilePath();
        if (rootObject) {
            QTimer::singleShot(0, rootObject, [rootObject, openPath, &appendStartupLog]() {
                // 注意：invokeMethod 的返回 bool 仅表示“方法被调用”，不代表加载成败；
                // openProjectAt 现返回 true/false 表示 loadProject 是否成功取出工程。
                QVariant loadedRet;
                QMetaObject::invokeMethod(
                    rootObject, "openProjectAt", Q_RETURN_ARG(QVariant, loadedRet),
                    Q_ARG(QVariant, QVariant(openPath)));
                const bool loaded = loadedRet.toBool();
                const QVariantMap cpAfter = rootObject->property("currentProject").toMap();
                appendStartupLog(QStringLiteral("open-requested: %1 loaded=%2 projectId=%3 name=%4")
                                     .arg(openPath).arg(loaded)
                                     .arg(cpAfter.value(QStringLiteral("projectId")).toString())
                                     .arg(cpAfter.value(QStringLiteral("name")).toString()));
                if (!loaded)
                    qWarning() << "Failed to open project at" << openPath;
            });
        }
    }

    // 证据采集辅助：启动后把 shell 路由到指定页面（如 welcome..publish），再经 --screenshot-path 抓图。
    // 隐藏参数，不影响正常产品行为；与既有 --open / --screenshot-path 同属取证工具链。
    if (parser.isSet(QStringLiteral("open-sample"))) {
        if (rootObject) {
            QTimer::singleShot(0, rootObject, [rootObject, &appendStartupLog]() {
                const bool ok = QMetaObject::invokeMethod(rootObject, "openBundledSample");
                appendStartupLog(QStringLiteral("open-sample-requested ok=%1").arg(ok));
                if (!ok)
                    qWarning() << "Failed to open bundled sample";
            });
        }
    }
    if (parser.isSet(QStringLiteral("open-page"))) {
        if (rootObject) {
            const QString pageId = normalizedPageId(
                rootObject, parser.value(QStringLiteral("open-page")));
            // The --open action initially activates canvas to load the canonical
            // engineering document. Routing immediately to projectOverview/validation/publish from
            // another 0-ms timer may destroy canvas before its first onLoaded,
            // leaving the real project unready while the page looks populated.
            // For screenshots, route only after actual project readiness.
            const bool waitForProject = parser.isSet(QStringLiteral("open"))
                                     || parser.isSet(QStringLiteral("open-sample"));
            auto *routeTimer = new QTimer(rootObject);
            int attempts = 0;
            QObject::connect(routeTimer, &QTimer::timeout, rootObject,
                [rootObject, pageId, waitForProject, routeTimer, attempts,
                 &appendStartupLog]() mutable {
                    ++attempts;
                    if (waitForProject
                        && !rootObject->property("projectReady").toBool()) {
                        if (attempts < 50)
                            return;
                        appendStartupLog(QStringLiteral(
                            "open-page-aborted: project not ready for %1").arg(pageId));
                        qWarning() << "Not routing screenshot to" << pageId
                                   << "because canonical project did not become ready";
                        routeTimer->stop();
                        routeTimer->deleteLater();
                        return;
                    }
                    const bool ok = QMetaObject::invokeMethod(
                        rootObject, "activatePage", Q_ARG(QVariant, QVariant(pageId)));
                    const QString actualPage =
                        rootObject->property("activePageId").toString();
                    appendStartupLog(QStringLiteral("open-page-requested: %1 ok=%2 actual=%3")
                                         .arg(pageId).arg(ok).arg(actualPage));
                    if (!ok || actualPage != pageId)
                        qWarning() << "Failed to activate requested page" << pageId;
                    routeTimer->stop();
                    routeTimer->deleteLater();
                });
            routeTimer->start(100);
        }
    }
    // 证据采集辅助：启动后于 canvas 画布真实选中指定 id 的图元（等同鼠标点选），
    // 使右侧检查器渲染出属性/Binding 控件。
    if (parser.isSet(QStringLiteral("select-widget"))) {
        const QString wid = parser.value(QStringLiteral("select-widget"));
        if (rootObject) {
            // 重试直到画布就绪（openBundledSample 为异步工程加载）。
            QTimer::singleShot(1500, rootObject, [rootObject, wid, &appendStartupLog]() {
                auto *retry = new QTimer(rootObject);
                int attempts = 0;
                QObject::connect(retry, &QTimer::timeout, rootObject,
                                 [rootObject, wid, &appendStartupLog, retry, attempts]() mutable {
                    QVariant ret;
                    QMetaObject::invokeMethod(
                        rootObject, "selectWidgetById", Q_RETURN_ARG(QVariant, ret),
                        Q_ARG(QVariant, QVariant(wid)));
                    const bool ok = ret.toBool();
                    ++attempts;
                    appendStartupLog(QStringLiteral("select-widget-requested: %1 ok=%2 attempt=%3")
                                         .arg(wid).arg(ok).arg(attempts));
                    if (ok || attempts >= 12)
                        retry->stop();
                });
                retry->start(500);
            });
        }
    }

    // 证据采集辅助：启动后执行真实「校验」命令，使 validation 呈现分级结果（阻断/警告/摘要）。
    if (parser.isSet(QStringLiteral("run-validation")) && rootObject) {
        QTimer::singleShot(2000, rootObject, [rootObject, &appendStartupLog]() {
            const bool invoked = QMetaObject::invokeMethod(rootObject, "runValidation");
            appendStartupLog(QStringLiteral("run-validation-requested ok=%1").arg(invoked));
        });
    }

    QObject::connect(&app, &QGuiApplication::lastWindowClosed, &app, [&appendStartupLog]() {
        appendStartupLog(QStringLiteral("designer lastWindowClosed"));
    });
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &app, [&appendStartupLog]() {
        appendStartupLog(QStringLiteral("designer aboutToQuit"));
    });

    if (parser.isSet(QStringLiteral("automation-save"))) {
        QTimer::singleShot(0, rootObject, [rootObject]() {
            QMetaObject::invokeMethod(rootObject, "runAutomationScenarioIfRequested");
        });
    }

    tagService.release();
    return app.exec();
}

#include "main.moc"   // SampleHelper 含 Q_OBJECT，AUTOMOC 要求本文件包含自身 moc 输出
