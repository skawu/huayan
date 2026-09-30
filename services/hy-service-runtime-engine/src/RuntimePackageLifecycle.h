#pragma once

#include "EnvironmentBindingResolver.h"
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
    EnvironmentRejected,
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
    std::optional<RuntimeEnvironmentSelection> environment;
    std::string diagnostic;
    std::vector<RuntimePackageDiagnostic> admissionDiagnostics;
    std::vector<EnvironmentBindingDiagnostic> environmentDiagnostics;
};

/// Bounded #1437 PoC composition. It owns no ProjectDocument path and has no
/// `latest`/mock/localhost fallback. All activation uses bytes from the immutable
/// local store and explicit site-local EnvironmentBindingSet facts.
class RuntimePackageLifecycle final {
public:
    RuntimePackageLifecycle(std::filesystem::path runtimeStoreRoot,
                            RuntimeAdmissionTarget target = {});

    [[nodiscard]] RuntimePackageLifecycleResult admitAndActivate(
        const std::filesystem::path& packageRoot,
        const std::string& profileId,
        const std::filesystem::path& environmentBindingSetPath = {});

    /// Reactivate a retained digest-addressed package through the same
    /// admission -> environment -> candidate -> activation protocol.
    [[nodiscard]] RuntimePackageLifecycleResult activateStored(
        const std::string& packageId,
        const std::string& packageDigest,
        const std::string& profileId,
        const std::filesystem::path& environmentBindingSetPath = {});

    /// Process restart/recovery. For packages with environment requirements the
    /// caller supplies the explicit selected binding-set file. Its identity,
    /// revision and non-secret digest must match the durable activation record;
    /// a changed binding requires explicit reactivation instead of silent drift.
    [[nodiscard]] RuntimePackageLifecycleResult recoverActive(
        const std::filesystem::path& environmentBindingSetPath = {});

private:
    [[nodiscard]] EnvironmentBindingResolutionResult resolveEnvironment(
        const AdmittedRuntimePackage& package,
        const std::string& profileId,
        const std::filesystem::path& environmentBindingSetPath) const;

    RuntimePackageLifecycleResult activateAdmitted(
        const AdmittedRuntimePackage& package,
        const std::string& profileId,
        const std::filesystem::path& environmentBindingSetPath,
        bool persistFirst);

    RuntimePackageAdmission m_admission;
    RuntimePackageStore m_store;
    RuntimeActivationStore m_activation;
    RuntimeCandidateBuilder m_builder;
    EnvironmentBindingResolver m_environmentResolver;
};

} // namespace huayan::infrastructure::runtime
