#include "AdmittedPackageRuntime.h"

#include "runtime_native/RuntimePackageAdmission.h"

#include <QByteArray>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace huayan::runtime::package {

using huayan::infrastructure::runtime::RuntimePackageAdmission;

namespace {

QByteArray readFileBytes(const std::filesystem::path& path)
{
    QFile file(QString::fromStdString(path.string()));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

}  // namespace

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

    const QJsonDocument snapshot =
        QJsonDocument::fromJson(QByteArray::fromStdString(result.package->runtimeSnapshotJson));
    if (!snapshot.isObject()) {
        info.ok = false;
        info.error = QStringLiteral("admitted runtime-snapshot is not a JSON object");
        return info;
    }
    const QJsonObject root = snapshot.object();
    const QJsonObject source = root.value(QStringLiteral("source")).toObject();
    info.projectId = source.value(QStringLiteral("projectId")).toString();
    info.releaseBaselineId = source.value(QStringLiteral("releaseBaselineId")).toString();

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

    // Typed tag catalog (real dataTypes) from the admitted package resource.
    const QByteArray catalogBytes =
        readFileBytes(std::filesystem::path(packageRoot) / "resources" / "tag-catalog.json");
    if (!catalogBytes.isEmpty()) {
        const QJsonDocument catalog = QJsonDocument::fromJson(catalogBytes);
        const QJsonArray tags = catalog.object().value(QStringLiteral("tags")).toArray();
        for (const auto& tagValue : tags) {
            const QJsonObject tag = tagValue.toObject();
            AdmittedTag admitted;
            admitted.name = tag.value(QStringLiteral("name")).toString();
            admitted.dataType = tag.value(QStringLiteral("dataType")).toString();
            admitted.unit = tag.value(QStringLiteral("unit")).toString();
            admitted.description = tag.value(QStringLiteral("description")).toString();
            if (!admitted.name.isEmpty()) {
                info.tagDefinitions.append(admitted);
            }
        }
    }

    // Canonical project source (presentation pages) from the admitted package
    // resource. Read inside admit() so consumers never re-read a mutable file.
    const QByteArray projectBytes =
        readFileBytes(std::filesystem::path(packageRoot) / "resources" / "project.json");
    if (!projectBytes.isEmpty()) {
        info.projectSourceJson = QString::fromUtf8(projectBytes);
    }

    return info;
}

QString AdmittedPackageRuntime::resolveBrokerUrl(const QString& approvedBrokerUrl)
{
    // #2966 environment isolation: the package's dataConnections endpoint is a
    // CANDIDATE, not an authorization. Only an approved site broker (runtime
    // config / explicit --broker) may be used for a real connection.
    return approvedBrokerUrl;
}

}  // namespace huayan::runtime::package
