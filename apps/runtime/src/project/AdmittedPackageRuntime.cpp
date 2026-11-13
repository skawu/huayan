#include "AdmittedPackageRuntime.h"

#include "runtime_native/RuntimePackageAdmission.h"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace huayan::runtime::package {

using huayan::infrastructure::runtime::RuntimePackageAdmission;

AdmittedPackageInfo AdmittedPackageRuntime::admit(const std::filesystem::path& packageRoot)
{
    AdmittedPackageInfo info;

    const auto result = RuntimePackageAdmission().admit(packageRoot);
    if (!result.admitted || !result.package) {
        QString error = QStringLiteral("runtime package admission rejected");
        for (const auto& diagnostic : result.diagnostics) {
            error += QStringLiteral(" [%1: %2]")
                         .arg(QString::fromStdString(diagnostic.code),
                              QString::fromStdString(diagnostic.message));
        }
        info.error = error;
        return info;
    }

    info.ok = true;
    info.packageId = QString::fromStdString(result.package->packageId);
    info.packageDigest = QString::fromStdString(result.package->packageDigest);

    const QJsonDocument doc =
        QJsonDocument::fromJson(QByteArray::fromStdString(result.package->runtimeSnapshotJson));
    if (!doc.isObject()) {
        info.ok = false;
        info.error = QStringLiteral("admitted runtime-snapshot is not a JSON object");
        return info;
    }
    const QJsonObject root = doc.object();
    info.projectId = root.value(QStringLiteral("source"))
                         .toObject()
                         .value(QStringLiteral("projectId"))
                         .toString();

    for (const auto& binding : root.value(QStringLiteral("bindings")).toArray()) {
        const QJsonObject object = binding.toObject();
        if (object.value(QStringLiteral("sourceType")).toString() != QStringLiteral("tag")) {
            continue;
        }
        const QString ref = object.value(QStringLiteral("sourceRef")).toString();
        if (!ref.isEmpty() && !info.tagPaths.contains(ref)) {
            info.tagPaths.append(ref);
        }
    }

    for (const auto& connection : root.value(QStringLiteral("dataConnections")).toArray()) {
        const QString endpoint =
            connection.toObject().value(QStringLiteral("endpoint")).toString();
        if (!endpoint.isEmpty() && !info.connectionEndpoints.contains(endpoint)) {
            info.connectionEndpoints.append(endpoint);
        }
    }

    return info;
}

QString AdmittedPackageRuntime::resolveBrokerUrl(const QString& explicitUrl,
                                                 const AdmittedPackageInfo& info)
{
    if (!explicitUrl.isEmpty()) {
        return explicitUrl;
    }
    for (const QString& endpoint : info.connectionEndpoints) {
        if (endpoint.startsWith(QStringLiteral("tcp://"))
            || endpoint.startsWith(QStringLiteral("mqtt://"))
            || endpoint.startsWith(QStringLiteral("ssl://"))) {
            return endpoint;
        }
    }
    return QString();
}

}  // namespace huayan::runtime::package
