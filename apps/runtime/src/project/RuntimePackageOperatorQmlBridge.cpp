#include "project/RuntimePackageOperatorQmlBridge.h"
#include "project/RuntimePackageOperatorOutput.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>

RuntimePackageOperatorQmlBridge::RuntimePackageOperatorQmlBridge(QObject* parent)
    : QObject(parent)
{
    // Consent is local to the operator's workstation, never a package-owned
    // setting. Default remains OFF, including first install and upgrade.
    const QSettings settings;
    m_autoResumeEnabled = settings.value(
        QStringLiteral("runtime/s0/auto-resume-enabled"), false).toBool();
    m_readOnlyTimeout.setSingleShot(true);
    m_readOnlyTimeout.setInterval(30000);
    connect(&m_readOnlyTimeout, &QTimer::timeout, this, [this] {
        if (!m_busy) return;
        // Only environment/recover/run-plan requests install this watchdog.
        // Activation and binding commits must reach their own durable outcome.
        // Do not issue operationFinished before the old process has actually
        // exited: otherwise a new process can start and inherit a late
        // QProcess::finished callback from this killed operation.
        m_readTimedOut = true;
        m_process.kill();
    });
    connect(&m_process, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus exitStatus) {
        if (!m_busy) return;
        if (m_readTimedOut) {
            complete(QStringLiteral("read_timeout"),
                     QStringLiteral("本地 Runtime 状态查询超时。请检查运行引擎后重试。"), false);
            return;
        }
        const QString output = QString::fromUtf8(m_process.readAllStandardOutput()).trimmed();
        const QString errors = QString::fromUtf8(m_process.readAllStandardError()).trimmed();
        // CLI status is authoritative only on stdout's first status line.
        // A diagnostic on stderr (or a later JSON/detail line) is not a
        // successful operation result even when the process exits with 0.
        const QString statusToken =
            huayan::runtime::operator_ui::extractCliOutputToken(
                output, QStringLiteral("status"));
        // Only stdout can authorize success. For presentation ONLY, retain
        // two explicit fail-closed root-lock diagnostic codes from stderr so
        // the UI can distinguish another writer from broken local storage.
        const QString failureToken =
            huayan::runtime::operator_ui::extractCliOutputToken(
                errors, QStringLiteral("status"));
        const bool rootLockBusy = failureToken == QStringLiteral("runtime_root_busy");
        const bool rootLockFailed =
            failureToken == QStringLiteral("runtime_root_lock_failed");
        const QString result = !statusToken.isEmpty() ? statusToken
            : rootLockBusy ? QStringLiteral("runtime_root_busy")
            : rootLockFailed ? QStringLiteral("runtime_root_lock_failed")
            : QStringLiteral("unknown");
        const bool accepted = exitStatus == QProcess::NormalExit && exitCode == 0
            && huayan::runtime::operator_ui::isCompleteCliOperationResult(
                m_operation, result, output);
        QVariantMap plan;
        bool planAccepted = true;
        if (result == QStringLiteral("plan_ready")) {
            static const QString prefix = QStringLiteral("executionPlanJson=");
            const auto lines = output.split(QLatin1Char('\n'));
            for (const auto& line : lines) {
                if (!line.startsWith(prefix)) continue;
                QJsonParseError jsonError;
                const auto json = QJsonDocument::fromJson(
                    line.mid(prefix.size()).toUtf8(), &jsonError);
                if (jsonError.error == QJsonParseError::NoError && json.isObject())
                    plan = json.object().toVariantMap();
                break;
            }
            const auto metrics = plan.value(QStringLiteral("metrics")).toList();
            planAccepted = plan.value(QStringLiteral("contract")).toString()
                            == QStringLiteral("huayan.runtime-s0-execution-plan/1")
                && !plan.value(QStringLiteral("mqttEndpoint")).toString().isEmpty()
                && !plan.value(QStringLiteral("packageDigest")).toString().isEmpty()
                // A plan lacking binding provenance cannot authorize S0: the
                // independent run-plan consumer requires this same field.
                && !plan.value(QStringLiteral("bindingDigest")).toString().isEmpty()
                && metrics.size() == 4;
        }
        // These readiness facts come from the Runtime engine output, never
        // from button clicks, user input or a QML-guessed state.
        const auto outputToken = [&output](const QString& key) -> QString {
            return huayan::runtime::operator_ui::extractCliOutputToken(output, key);
        };
        const bool verified = accepted && planAccepted;
        if (m_operation == QStringLiteral("environment")) {
            m_environmentConfigured = verified
                && result == QStringLiteral("environment_selected");
            m_environmentRevision = m_environmentConfigured
                ? outputToken(QStringLiteral("revision")).toULongLong() : 0;
            m_configuredEndpoint = m_environmentConfigured
                ? outputToken(QStringLiteral("endpoint")) : QString{};
            if (!m_environmentRevision || m_configuredEndpoint.isEmpty()) {
                m_environmentConfigured = false;
                m_environmentRevision = 0;
                m_configuredEndpoint.clear();
            }
            // The previously displayed selection is not trusted until the
            // subsequent explicit recover() call checks the latest binding.
            m_activationUsable = false;
            m_activePackageId.clear();
        } else if (m_operation == QStringLiteral("configure-mqtt")) {
            if (verified && result == QStringLiteral("environment_saved")) {
                m_environmentRevision =
                    outputToken(QStringLiteral("revision")).toULongLong();
                m_configuredEndpoint = outputToken(QStringLiteral("endpoint"));
                // A successful CLI exit is insufficient for the UI readiness
                // contract unless the selected environment has both revision
                // and a usable resolved endpoint token.
                m_environmentConfigured = m_environmentRevision > 0
                    && !m_configuredEndpoint.isEmpty();
                // Binding-set revision changed. Existing package selection
                // must be re-validated before it can drive a monitor session.
                m_activationUsable = false;
                m_activePackageId.clear();
            }
        } else if (m_operation == QStringLiteral("activate")
                   || m_operation == QStringLiteral("reactivate")
                   || m_operation == QStringLiteral("recover")) {
            if (verified && (result == QStringLiteral("activated")
                             || result == QStringLiteral("active_recovered"))) {
                m_activationUsable = true;
                m_activePackageId = outputToken(QStringLiteral("packageId"));
            } else {
                m_activationUsable = false;
                m_activePackageId.clear();
            }
        } else if (m_operation == QStringLiteral("run-plan")
                   && !verified) {
            m_activationUsable = false;
        }
        m_executionPlan = verified ? plan : QVariantMap{};
        // A plan can authorize at most one S0 connection start. An older
        // successful query must never serve as reusable QML start authority.
        m_planPermitAvailable = verified
            && m_operation == QStringLiteral("run-plan")
            && result == QStringLiteral("plan_ready");
        // Display only the bounded status line; full plan remains a typed
        // QML property and never gets mistaken for free-form diagnostics.
        const auto message = rootLockBusy
            ? QStringLiteral("同一本地 Runtime 正由另一个进程操作，本次请求已拒绝。"
                             "不会自动重试或抢占；请等待该操作结束后手动重试。")
            : rootLockFailed
                ? QStringLiteral("本地 Runtime 独占锁不可用，已拒绝操作以保护运行包"
                                 "与现场配置。请检查数据目录权限及锁文件。")
                : result == QStringLiteral("plan_ready") && verified
                    ? output.section(QLatin1Char('\n'), 0, 0).trimmed()
                    : (output + QStringLiteral("\n") + errors).trimmed();
        // operationFinished is synchronous and may start a new QProcess.
        // Keep this finished process's accepted payload stable across callbacks.
        const bool planReady = accepted && planAccepted
            && result == QStringLiteral("plan_ready");
        const QVariantMap finishedPlan = planReady ? plan : QVariantMap{};
        complete(accepted && !planAccepted ? QStringLiteral("invalid_run_plan") : result,
                 message.left(4096), accepted && planAccepted);
        if (planReady)
            emit executionPlanReady(finishedPlan);
    });
    connect(&m_process, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart && m_busy) {
            complete(QStringLiteral("engine_unavailable"),
                     QStringLiteral("无法启动本地 Runtime 引擎：") + m_process.errorString(),
                     false);
        }
    });
}

bool RuntimePackageOperatorQmlBridge::available() const
{
    const QFileInfo binary(engineProgram());
    return binary.isFile() && binary.isExecutable();
}

bool RuntimePackageOperatorQmlBridge::busy() const
{
    return m_busy;
}

bool RuntimePackageOperatorQmlBridge::bundledPumpAvailable() const
{
    const QString folder = QCoreApplication::applicationDirPath()
                           + QStringLiteral("/trialbundle/reference-pump");
    return QFileInfo(folder + QStringLiteral("/manifest.json")).isFile()
        && QFileInfo(folder + QStringLiteral("/runtime-snapshot.json")).isFile();
}

QString RuntimePackageOperatorQmlBridge::runtimeRoot() const
{
    // One site-local Runtime root shared by all calls into the Qt-free engine.
    // Fail closed if the platform cannot resolve the user's app-local root:
    // appending to an empty string would otherwise silently yield the absolute
    // "/runtime-packages" directory outside the user's authorized data area.
    const QString appLocal = QStandardPaths::writableLocation(
        QStandardPaths::AppLocalDataLocation);
    if (appLocal.trimmed().isEmpty())
        return {};
    return QDir(appLocal).filePath(QStringLiteral("runtime-packages"));
}

QString RuntimePackageOperatorQmlBridge::engineProgram() const
{
#ifdef Q_OS_WIN
    return QCoreApplication::applicationDirPath()
           + QStringLiteral("/hy-service-runtime-engine.exe");
#else
    return QCoreApplication::applicationDirPath()
           + QStringLiteral("/hy-service-runtime-engine");
#endif
}

void RuntimePackageOperatorQmlBridge::complete(const QString& state,
                                                const QString& message,
                                                bool success)
{
    const QString finishedOperation = m_operation;
    m_readOnlyTimeout.stop();
    m_status = state;
    m_detail = message;
    m_busy = false;
    m_readTimedOut = false;
    emit stateChanged();
    emit operationFinished(finishedOperation, success);
}

void RuntimePackageOperatorQmlBridge::startOperation(
    const QString& name, const QStringList& arguments)
{
    if (m_busy) return;
    m_operation = name;
    if (!available()) {
        complete(QStringLiteral("engine_unavailable"),
                 QStringLiteral("未找到 Runtime 引擎可执行程序。请安装包含 "
                                "hy-service-runtime-engine 的完整运行包。"),
                 false);
        return;
    }
    const QString root = runtimeRoot();
    if (root.trimmed().isEmpty()) {
        complete(QStringLiteral("storage_unavailable"),
                 QStringLiteral("无法获取本地 Runtime 数据目录。"), false);
        return;
    }
    m_status = QStringLiteral("working");
    m_planPermitAvailable = false;
    m_readTimedOut = false;
    m_detail.clear();
    m_executionPlan.clear();
    m_busy = true;
    emit stateChanged();

    QStringList args{QStringLiteral("runtime-package"), name,
                     QStringLiteral("--root"), root};
    args.append(arguments);
    m_process.setProgram(engineProgram());
    m_process.setArguments(args);
    m_process.setWorkingDirectory(QCoreApplication::applicationDirPath());
    // Arm the watchdog BEFORE start(): FailedToStart may fire synchronously,
    // and complete() must be able to disarm it. Starting it afterwards could
    // attach the old query's timer to a reentrant activation operation.
    m_readOnlyTimeout.stop();
    if (name == QStringLiteral("environment")
        || name == QStringLiteral("recover")
        || name == QStringLiteral("run-plan"))
        m_readOnlyTimeout.start();
    m_process.start();
}

void RuntimePackageOperatorQmlBridge::configureMqtt(
    const QString& profile, const QString& endpoint)
{
    // An invalid second invocation must not call complete() for the active
    // QProcess and falsely release its exclusive operation ownership.
    if (m_busy) return;
    // No shell expansion and no secret/credentials in this V0.1 workflow.
    const QRegularExpression safeId(QStringLiteral("^[A-Za-z0-9._-]+$"));
    if (!safeId.match(profile).hasMatch() || endpoint.trimmed().isEmpty()) {
        complete(QStringLiteral("invalid_parameters"),
                 QStringLiteral("Runtime Profile 或 MQTT 地址无效。"), false);
        return;
    }
    startOperation(QStringLiteral("configure-mqtt"),
                   {QStringLiteral("--profile"), profile,
                    QStringLiteral("--endpoint"), endpoint.trimmed()});
}

void RuntimePackageOperatorQmlBridge::activatePackage(
    const QString& profile, const QUrl& packageFolder)
{
    if (m_busy) return;
    const QRegularExpression safeId(QStringLiteral("^[A-Za-z0-9._-]+$"));
    const QString folder = packageFolder.isLocalFile()
        ? packageFolder.toLocalFile() : QString{};
    if (!safeId.match(profile).hasMatch() || folder.isEmpty()
        || !QFileInfo(folder).isDir()) {
        complete(QStringLiteral("invalid_parameters"),
                 QStringLiteral("请选择本机 RuntimePackage 文件夹和有效运行环境。"),
                 false);
        return;
    }
    startOperation(QStringLiteral("activate"),
                   {QStringLiteral("--profile"), profile,
                    QStringLiteral("--package"), folder});
}

void RuntimePackageOperatorQmlBridge::inspectEnvironment(const QString& profile)
{
    if (m_busy) return;
    const QRegularExpression safeId(QStringLiteral("^[A-Za-z0-9._-]+$"));
    if (!safeId.match(profile).hasMatch()) {
        complete(QStringLiteral("invalid_parameters"),
                 QStringLiteral("Runtime Profile 无效。"), false);
        return;
    }
    startOperation(QStringLiteral("environment"),
                   {QStringLiteral("--profile"), profile});
}

void RuntimePackageOperatorQmlBridge::recover()
{
    startOperation(QStringLiteral("recover"), {});
}

bool RuntimePackageOperatorQmlBridge::beginApprovedMonitoring()
{
    // An operator-selected run-plan must have been returned successfully
    // by the independent RuntimePackage engine. QML cannot arm S0 by setting
    // an arbitrary Boolean or supplying a guessed MQTT endpoint.
    if (m_busy || !m_planPermitAvailable
        || m_operation != QStringLiteral("run-plan")
        || m_status != QStringLiteral("plan_ready")
        || m_executionPlan.value(QStringLiteral("contract")).toString()
           != QStringLiteral("huayan.runtime-s0-execution-plan/1")
        || m_executionPlan.value(QStringLiteral("packageDigest")).toString().isEmpty()
        || m_executionPlan.value(QStringLiteral("bindingDigest")).toString().isEmpty()
        || m_executionPlan.value(QStringLiteral("mqttEndpoint")).toString().isEmpty())
        return false;

    m_planPermitAvailable = false;
    emit approvedMonitoringRequested();
    return true;
}

void RuntimePackageOperatorQmlBridge::loadActivePlan(const QString& profile)
{
    if (m_busy) return;
    const QRegularExpression safeId(QStringLiteral("^[A-Za-z0-9._-]+$"));
    if (!safeId.match(profile).hasMatch()) {
        complete(QStringLiteral("invalid_parameters"),
                 QStringLiteral("Runtime Profile 无效。"), false);
        return;
    }
    startOperation(QStringLiteral("run-plan"),
                   {QStringLiteral("--profile"), profile});
}

void RuntimePackageOperatorQmlBridge::activateBundledReferencePump(
    const QString& profile)
{
    if (m_busy) return;
    if (!bundledPumpAvailable()) {
        complete(QStringLiteral("package_unavailable"),
                 QStringLiteral("内置参考泵 RuntimePackage 不存在，请使用完整安装目录。"),
                 false);
        return;
    }
    const QString folder = QCoreApplication::applicationDirPath()
                           + QStringLiteral("/trialbundle/reference-pump");
    // The engine validates the package digest/content. Presence alone is not
    // admission and cannot activate a tampered or stale fixture.
    activatePackage(profile, QUrl::fromLocalFile(folder));
}

void RuntimePackageOperatorQmlBridge::setAutoResumeEnabled(bool enabled)
{
    if (m_autoResumeEnabled == enabled)
        return;
    QSettings settings;
    settings.setValue(QStringLiteral("runtime/s0/auto-resume-enabled"), enabled);
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        // Preference storage is separate from an in-flight package operation.
        // Do not complete an unrelated recover/activate job on settings error.
        m_detail = QStringLiteral("无法保存本机自动恢复设置；保持原设置。");
        emit stateChanged();
        return;
    }
    m_autoResumeEnabled = enabled;
    emit settingsChanged();
}
