#include "RuntimePackageLifecycle.h"

namespace huayan::infrastructure::runtime {

RuntimePackageLifecycle::RuntimePackageLifecycle(
    std::filesystem::path runtimeStoreRoot,
    RuntimeAdmissionTarget target)
    : m_admission(std::move(target))
    , m_store(runtimeStoreRoot)
    , m_activation(std::move(runtimeStoreRoot))
{
}

RuntimePackageLifecycleResult RuntimePackageLifecycle::admitAndActivate(
    const std::filesystem::path& packageRoot,
    const std::string& profileId,
    const std::string& environmentBindingId)
{
    const auto admitted = m_admission.admit(packageRoot);
    if (!admitted.admitted || !admitted.package) {
        RuntimePackageLifecycleResult result;
        result.status = RuntimePackageLifecycleStatus::Rejected;
        result.admissionDiagnostics = admitted.diagnostics;
        if (!admitted.diagnostics.empty()) result.diagnostic = admitted.diagnostics.front().message;
        return result;
    }
    return activateAdmitted(*admitted.package, profileId, environmentBindingId, true);
}

RuntimePackageLifecycleResult RuntimePackageLifecycle::activateStored(
    const std::string& packageId,
    const std::string& packageDigest,
    const std::string& profileId,
    const std::string& environmentBindingId)
{
    RuntimePackageLifecycleResult result;
    const auto stored = m_store.resolve(packageId, packageDigest);
    if (!stored) {
        result.status = RuntimePackageLifecycleStatus::Rejected;
        result.packageId = packageId;
        result.packageDigest = packageDigest;
        result.diagnostic = "retained immutable RuntimePackage is not available";
        return result;
    }
    const auto admitted = m_admission.admit(*stored);
    if (!admitted.admitted || !admitted.package) {
        result.status = RuntimePackageLifecycleStatus::Rejected;
        result.packageId = packageId;
        result.packageDigest = packageDigest;
        result.admissionDiagnostics = admitted.diagnostics;
        result.diagnostic = admitted.diagnostics.empty()
            ? "stored package re-admission failed"
            : admitted.diagnostics.front().message;
        return result;
    }
    return activateAdmitted(*admitted.package, profileId, environmentBindingId, false);
}

RuntimePackageLifecycleResult RuntimePackageLifecycle::recoverActive()
{
    RuntimePackageLifecycleResult result;
    std::string diagnostic;
    if (!m_activation.recover(&diagnostic)) {
        result.status = RuntimePackageLifecycleStatus::RecoveryRequired;
        result.diagnostic = diagnostic;
        return result;
    }

    const auto state = m_activation.state();
    if (!state.active) {
        result.status = RuntimePackageLifecycleStatus::NoActive;
        return result;
    }

    const auto stored = m_store.resolve(state.active->packageId, state.active->packageDigest);
    if (!stored) {
        result.status = RuntimePackageLifecycleStatus::RecoveryRequired;
        result.packageId = state.active->packageId;
        result.packageDigest = state.active->packageDigest;
        result.diagnostic = "active selection points to missing retained RuntimePackage";
        return result;
    }

    const auto admitted = m_admission.admit(*stored);
    if (!admitted.admitted || !admitted.package) {
        result.status = RuntimePackageLifecycleStatus::RecoveryRequired;
        result.packageId = state.active->packageId;
        result.packageDigest = state.active->packageDigest;
        result.admissionDiagnostics = admitted.diagnostics;
        result.diagnostic = admitted.diagnostics.empty()
            ? "active retained package failed re-admission"
            : admitted.diagnostics.front().message;
        return result;
    }

    const auto candidate = m_builder.build(*admitted.package);
    if (candidate.status != CandidateBuildStatus::ReadyInactive || !candidate.candidate) {
        result.status = RuntimePackageLifecycleStatus::RecoveryRequired;
        result.packageId = admitted.package->packageId;
        result.packageDigest = admitted.package->packageDigest;
        result.diagnostic = candidate.diagnostic;
        return result;
    }

    result.status = RuntimePackageLifecycleStatus::ActiveRecovered;
    result.packageId = candidate.candidate->packageId;
    result.packageDigest = candidate.candidate->packageDigest;
    result.runtimeMarker = candidate.candidate->runtimeMarker;
    return result;
}

RuntimePackageLifecycleResult RuntimePackageLifecycle::activateAdmitted(
    const AdmittedRuntimePackage& package,
    const std::string& profileId,
    const std::string& environmentBindingId,
    bool persistFirst)
{
    RuntimePackageLifecycleResult result;
    result.packageId = package.packageId;
    result.packageDigest = package.packageDigest;

    const AdmittedRuntimePackage* candidatePackage = &package;
    std::optional<AdmittedRuntimePackage> storedAdmitted;

    if (persistFirst) {
        const auto stored = m_store.commit(package);
        if (!stored.committed) {
            result.status = RuntimePackageLifecycleStatus::StoreFailed;
            result.diagnostic = stored.diagnostic;
            return result;
        }
        const auto reAdmitted = m_admission.admit(stored.packageRoot);
        if (!reAdmitted.admitted || !reAdmitted.package) {
            result.status = RuntimePackageLifecycleStatus::StoreFailed;
            result.admissionDiagnostics = reAdmitted.diagnostics;
            result.diagnostic = reAdmitted.diagnostics.empty()
                ? "stored RuntimePackage did not independently re-admit"
                : reAdmitted.diagnostics.front().message;
            return result;
        }
        storedAdmitted = *reAdmitted.package;
        candidatePackage = &*storedAdmitted;
    }

    const auto candidate = m_builder.build(*candidatePackage);
    if (candidate.status != CandidateBuildStatus::ReadyInactive || !candidate.candidate) {
        result.status = RuntimePackageLifecycleStatus::CandidateFailed;
        result.diagnostic = candidate.diagnostic;
        return result;
    }

    const auto activated = m_activation.activate(
        *candidate.candidate, profileId, environmentBindingId);
    switch (activated.status) {
    case ActivationCommitStatus::Committed:
        result.status = RuntimePackageLifecycleStatus::Activated;
        result.runtimeMarker = candidate.candidate->runtimeMarker;
        return result;
    case ActivationCommitStatus::PreCommitFailed:
        result.status = RuntimePackageLifecycleStatus::PreCommitFailed;
        result.diagnostic = activated.diagnostic;
        return result;
    case ActivationCommitStatus::RecoveryRequired:
        result.status = RuntimePackageLifecycleStatus::RecoveryRequired;
        result.diagnostic = activated.diagnostic;
        return result;
    }

    result.status = RuntimePackageLifecycleStatus::RecoveryRequired;
    result.diagnostic = "unknown activation result";
    return result;
}

} // namespace huayan::infrastructure::runtime
