#include "project/S0TrialBundleQmlBridge.h"

#include <filesystem>

#include <QSettings>
#include <QUrl>

#include "project/runtimecanonicalload.h"

namespace huayan {
namespace runtime {
namespace s0 {

namespace {
const QString& lastEndpointKey()
{
    static const QString key =
        QStringLiteral("trial-bundle/reference-pump/last-successful-mqtt-endpoint");
    return key;
}

bool isNonSecretBrokerEndpoint(const QString& input)
{
    if (input.isEmpty() || input.size() > 512) return false;
    const QUrl url(input, QUrl::StrictMode);
    return url.isValid() && url.scheme() == QStringLiteral("tcp")
        && !url.host().isEmpty() && url.port(-1) > 0 && url.port(-1) <= 65535
        && url.userInfo().isEmpty() && url.path().isEmpty()
        && !url.hasQuery() && !url.hasFragment();
}
} // namespace

QString S0TrialBundleQmlBridge::preferredBrokerEndpoint() const
{
    QSettings preferences;
    const auto endpoint = preferences.value(lastEndpointKey()).toString();
    return isNonSecretBrokerEndpoint(endpoint) ? endpoint : QString{};
}

bool S0TrialBundleQmlBridge::rememberBrokerEndpoint(const QString& endpoint)
{
    const auto clean = endpoint.trimmed();
    if (!isNonSecretBrokerEndpoint(clean)) return false;
    QSettings preferences;
    preferences.setValue(lastEndpointKey(), clean);
    preferences.sync();
    if (preferences.status() != QSettings::NoError) return false;
    emit preferredBrokerEndpointChanged();
    return true;
}

void S0TrialBundleQmlBridge::forgetBrokerEndpoint()
{
    QSettings preferences;
    preferences.remove(lastEndpointKey());
    preferences.sync();
    emit preferredBrokerEndpointChanged();
}

bool S0TrialBundleQmlBridge::loadReferencePump(const QString& canonicalJsonPath)
{
    namespace fs = std::filesystem;
#ifdef Q_OS_WIN
    const auto path = fs::path(canonicalJsonPath.toStdWString());
#else
    const auto path = fs::path(canonicalJsonPath.toUtf8().constData());
#endif
    const auto load = huayan::runtime::loadRuntimeProjectFromCanonicalPath(path);
    if (!load.ok()) return false;
    m_monitor = S0TrialBundleMonitor::fromDocument(load.document);
    // Loading a reference model does not establish a real MQTT connection.
    m_monitor.setConnection(S0ConnectionState::Disconnected);
    emit monitorChanged();
    return m_monitor.admissible();
}

}  // namespace s0
}  // namespace runtime
}  // namespace huayan
