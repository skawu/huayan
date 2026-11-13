#pragma once

#include <filesystem>
#include <string>

namespace huayan::service::engineeringpackage {

enum class AdmissionState {
    CandidateReadyInactive,  // verified + environment resolved, ready to activate
    CandidateRejected,       // integrity / tamper failure
    ActivationCommitted,     // durable activation persisted
    RecoverySucceeded,       // restart matched retained activation
    RecoveryRequired         // restart provenance mismatch / unresolvable
};

// Integrity-first verification of a formal RuntimePackage.
struct PackageVerification {
    bool ok = false;
    std::string error;
    std::string packageId;
    std::string projectId;
    std::string projectRevision;
    std::string snapshotSha256;
    std::string packageDigest;
};

// Result of resolving a package's environment requirements against a site
// environment-binding-set/1.
struct EnvironmentResolution {
    bool ok = false;
    std::string error;
    std::string bindingSetId;
    std::string nonSecretDigest;  // SHA-256 over the resolved non-secret bindings
};

// Formal RuntimePackage admission: integrity verification (SHA-256), environment
// binding resolution, durable activation commit, and restart recovery.
// Faithful to the #2966 contract (manifest/1 + snapshot/1 + environment-binding-set/1)
// but self-contained so it builds/verifies against the current tree.
class FormalRuntimePackageAdmission {
public:
    // Verify snapshot sha256 and package digest. Returns ok=false on tamper.
    PackageVerification verifyPackage(const std::filesystem::path& manifestPath,
                                     const std::filesystem::path& snapshotPath) const;

    // Resolve manifest.environmentRequirements against the site binding set.
    EnvironmentResolution resolveEnvironment(const std::filesystem::path& manifestPath,
                                            const std::filesystem::path& bindingSetPath,
                                            const std::string& runtimeProfileId) const;

    // Persist durable activation (provenance) so a restart can recover.
    AdmissionState activate(const std::filesystem::path& manifestPath,
                           const EnvironmentResolution& env,
                           const std::filesystem::path& activationPath,
                           const std::string& runtimeProfileId) const;

    // On restart: re-verify + re-resolve and compare provenance with the retained
    // activation. Succeeded if they match; otherwise RecoveryRequired.
    AdmissionState recover(const std::filesystem::path& manifestPath,
                          const std::filesystem::path& snapshotPath,
                          const std::filesystem::path& bindingSetPath,
                          const std::filesystem::path& activationPath,
                          const std::string& runtimeProfileId) const;
};

}  // namespace huayan::service::engineeringpackage
