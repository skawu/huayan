#pragma once
///
/// Huayan — Runtime-side consumer of an admitted formal RuntimePackage (P0-D).
///
/// This is the "accepted Package -> independent Runtime" seam. It deliberately
/// delegates positive/negative acceptance to the ONE native #2966
/// `RuntimePackageAdmission::admit(packageRoot)` authority (no second validator),
/// then projects the admitted `runtime-snapshot/1` into the Runtime's tag/broker
/// needs:
///   * tag bindings (`bindings[].sourceRef` with `sourceType == "tag"`) become the
///     authoritative tag set the Runtime must register before samples are accepted;
///   * declared `dataConnections[].endpoint` are broker/transport candidates.
///
/// It never loads a raw `.hy` and never accepts an S0/legacy package: those are
/// rejected by `admit()` itself, so the Runtime cannot bypass admission.

#include <QString>
#include <QStringList>

#include <filesystem>

namespace huayan::runtime::package {

struct AdmittedPackageInfo {
    bool ok = false;
    QString error;
    QString packageId;
    QString projectId;
    QString packageDigest;
    QStringList tagPaths;             ///< tag bindings declared by the admitted package
    QStringList connectionEndpoints;  ///< dataConnections[].endpoint (transport candidates)
};

class AdmittedPackageRuntime {
public:
    /// Admit `packageRoot` through the native #2966 authority and project its snapshot.
    [[nodiscard]] static AdmittedPackageInfo admit(const std::filesystem::path& packageRoot);

    /// Resolve the broker endpoint for a real session. An explicit operator/test
    /// configuration always wins; otherwise the first usable `dataConnections`
    /// endpoint is used; otherwise empty (caller must fail closed, never mock).
    [[nodiscard]] static QString resolveBrokerUrl(const QString& explicitUrl,
                                                  const AdmittedPackageInfo& info);
};

}  // namespace huayan::runtime::package
