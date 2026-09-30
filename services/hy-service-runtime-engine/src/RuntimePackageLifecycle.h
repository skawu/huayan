#pragma once

#include "RuntimeActivation.h"
#include "RuntimePackageAdmission.h"
#include "RuntimePackageStore.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace huayan::infrastructure::runtime {

enum class RuntimePackageLifecycleStatus {
    Activated,
    Rejected,
    CandidateFailed,
    StoreFailed,
    PreCommitFailed,
    RecoveryRequired,
    ActiveRecovered,
    NoActive,
};

struct RuntimePackageLifecycleResult {
    RuntimePackageLifecycleStatus status{RuntimePackageLifecycleStatus::Rejected};
    std::string packageId;
    std::string packageDigest;
    std::string runtimeMarker;
    std::string diagnostic;
    std::vector<RuntimePackageDiagnostic> admissionDiagnostics;
};

/// Bounded #1437 PoC composition. It owns no ProjectDocument path and has no
/// `latest` fallback. All activation uses bytes from the immutable local store.
class RuntimePackageLifecycle final {
public:
    RuntimePackageLifecycle(std::filesystem::path runtimeStoreRoot,
                            RuntimeAdmissionTarget target = {});

    [[nodiscard]] RuntimePackageLifecycleResult admitAndActivate(
        const std::filesystem::path& packageRoot,
        const std::string& profileId,
        const std::string& environmentBindingId);

    /// Reactivate a retained digest-addressed package through the same
    /// admission -> candidate -> activation protocol (manual rollback seam).
    [[nodiscard]] RuntimePackageLifecycleResult activateStored(
        const std::string& packageId,
        const std::string& packageDigest,
        const std::string& profileId,
        const std::string& environmentBindingId);

    /// Process restart/recovery: reconcile durable activation selection, resolve
    /// retained immutable package bytes, re-admit and rebuild the active marker.
    [[nodiscard]] RuntimePackageLifecycleResult recoverActive();

private:
    RuntimePackageLifecycleResult activateAdmitted(
        const AdmittedRuntimePackage& package,
        const std::string& profileId,
        const std::string& environmentBindingId,
        bool persistFirst);

    RuntimePackageAdmission m_admission;
    RuntimePackageStore m_store;
    RuntimeActivationStore m_activation;
    RuntimeCandidateBuilder m_builder;
};

} // namespace huayan::infrastructure::runtime
