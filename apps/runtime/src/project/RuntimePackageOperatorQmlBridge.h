#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

// UI adapter for the #1437 Runtime engine operator command.
// This does NOT read/write RuntimePackage files or EnvironmentBindingSet JSON.
// The Qt-free Runtime engine remains the single admission/activation authority.
// Calls are asynchronous; the UI never blocks waiting for a service process.
class RuntimePackageOperatorQmlBridge final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool bundledPumpAvailable READ bundledPumpAvailable CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool environmentConfigured READ environmentConfigured NOTIFY stateChanged)
    Q_PROPERTY(qulonglong environmentRevision READ environmentRevision NOTIFY stateChanged)
    Q_PROPERTY(QString configuredEndpoint READ configuredEndpoint NOTIFY stateChanged)
    Q_PROPERTY(bool activationUsable READ activationUsable NOTIFY stateChanged)
    Q_PROPERTY(QString activePackageId READ activePackageId NOTIFY stateChanged)
    Q_PROPERTY(bool autoResumeEnabled READ autoResumeEnabled NOTIFY settingsChanged)
    Q_PROPERTY(QString operation READ operation NOTIFY stateChanged)
    Q_PROPERTY(QString status READ status NOTIFY stateChanged)
    Q_PROPERTY(QString detail READ detail NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap executionPlan READ executionPlan NOTIFY stateChanged)

public:
    explicit RuntimePackageOperatorQmlBridge(QObject* parent = nullptr);

    [[nodiscard]] bool available() const;
    [[nodiscard]] bool bundledPumpAvailable() const;
    [[nodiscard]] bool busy() const;
    [[nodiscard]] bool environmentConfigured() const { return m_environmentConfigured; }
    [[nodiscard]] qulonglong environmentRevision() const { return m_environmentRevision; }
    [[nodiscard]] QString configuredEndpoint() const { return m_configuredEndpoint; }
    [[nodiscard]] bool activationUsable() const { return m_activationUsable; }
    [[nodiscard]] QString activePackageId() const { return m_activePackageId; }
    [[nodiscard]] bool autoResumeEnabled() const { return m_autoResumeEnabled; }
    [[nodiscard]] QString operation() const { return m_operation; }
    [[nodiscard]] QString status() const { return m_status; }
    [[nodiscard]] QString detail() const { return m_detail; }
    [[nodiscard]] QVariantMap executionPlan() const { return m_executionPlan; }

    Q_INVOKABLE void configureMqtt(const QString& profile, const QString& endpoint);
    Q_INVOKABLE void activatePackage(const QString& profile, const QUrl& packageFolder);
    Q_INVOKABLE void activateBundledReferencePump(const QString& profile);
    Q_INVOKABLE void recover();
    Q_INVOKABLE void inspectEnvironment(const QString& profile);
    Q_INVOKABLE void loadActivePlan(const QString& profile);
    Q_INVOKABLE bool beginApprovedMonitoring();
    Q_INVOKABLE void setAutoResumeEnabled(bool enabled);

signals:
    void stateChanged();
    void settingsChanged();
    void operationFinished(const QString& operation, bool succeeded);
    void executionPlanReady(const QVariantMap& plan);
    void approvedMonitoringRequested();

private:
    void startOperation(const QString& name, const QStringList& arguments);
    [[nodiscard]] QString runtimeRoot() const;
    [[nodiscard]] QString engineProgram() const;
    void complete(const QString& status, const QString& message, bool success);

    QProcess m_process;
    // Bounded read-only health/recovery queries; never cancel a durable
    // activate/configure operation in the middle of a physical commit.
    QTimer m_readOnlyTimeout;
    QString m_operation;
    QString m_status{QStringLiteral("idle")};
    QString m_detail;
    QVariantMap m_executionPlan;
    bool m_busy{false};
    bool m_planPermitAvailable{false};
    bool m_readTimedOut{false};
    bool m_environmentConfigured{false};
    qulonglong m_environmentRevision{0};
    QString m_configuredEndpoint;
    bool m_activationUsable{false};
    QString m_activePackageId;
    bool m_autoResumeEnabled{false};
};
