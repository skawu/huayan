#include "project/S0TrialBundleQmlBridge.h"

#include <filesystem>

#include "project/runtimecanonicalload.h"

namespace huayan {
namespace runtime {
namespace s0 {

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
