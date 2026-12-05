#pragma once
///
/// Huayan — Runtime-side consumer of an admitted formal RuntimePackage (P0-D/E3).
///
/// Delegates positive/negative acceptance to the ONE native #2966
/// `RuntimePackageAdmission::admit(packageRoot)` authority (no second validator),
/// then projects the admitted package into the Runtime's needs:
///   * typed tags from the package resource `resources/tag-catalog.json`
///     (the honest type source derived from canonical `content.data.tags`);
///   * declared tag bindings (`bindings[].sourceRef`);
///   * declared `dataConnections[].endpoint` as *candidates only*;
///   * immutable `environmentRequirements` used for B2 controlled binding.
///
/// It never loads a raw `.hy` and never accepts an S0/legacy package: those are
/// rejected by `admit()` itself, so the Runtime cannot bypass admission.

#include "runtime_native/RuntimePackageAdmission.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <filesystem>
#include <vector>

namespace huayan::infrastructure::runtime {
struct RuntimeEnvironmentRequirement;
}

namespace huayan::runtime::package {

struct AdmittedTag {
    QString name;
    QString dataType;   ///< canonical dataType (double/int/bool/string/...), never defaulted
    QString unit;
    QString description;
};

struct AdmittedPackageInfo {
    bool ok = false;
    QString error;
    QString packageId;
    QString projectId;
    QString packageDigest;
    QString releaseBaselineId;
    QStringList tagPaths;              ///< tag bindings declared by the admitted package
    QList<AdmittedTag> tagDefinitions; ///< typed tags from resources/tag-catalog.json
    QStringList connectionEndpoints;   ///< dataConnections[].endpoint (candidates only)
    // Immutable environment requirements (from the native admission facts). A package
    // that declares none is environment-agnostic; a package that declares some must be
    // resolved against an authorized EnvironmentBindingSet before it may go ACTIVE (B2).
    std::vector<huayan::infrastructure::runtime::RuntimeEnvironmentRequirement> environmentRequirements;
    // Canonical project source carried inside the package (resources/project.json),
    // read back during admit() — the ONLY honest source of presentation pages for the
    // Runtime UI. Empty for older packages (which then cannot render, fail-closed).
    QString projectSourceJson;
};

class AdmittedPackageRuntime {
public:
    /// Admit `packageRoot` through the native #2966 authority and project its
    /// snapshot + typed tag catalog.
    [[nodiscard]] static AdmittedPackageInfo admit(const std::filesystem::path& packageRoot);

    /// Resolve the broker for a real session under #2966 environment isolation:
    /// ONLY an approved site broker (runtime config / explicit `--broker`) may be
    /// used. A package `dataConnections` endpoint is a CANDIDATE and is NEVER
    /// auto-returned here. Empty result => CandidateReadyInactive: the caller must
    /// not connect (no hidden site connection from package content).
    [[nodiscard]] static QString resolveBrokerUrl(const QString& approvedBrokerUrl);
};

}  // namespace huayan::runtime::package
