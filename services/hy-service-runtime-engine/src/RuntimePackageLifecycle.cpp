#include "RuntimePackageLifecycle.h"

namespace huayan::infrastructure::runtime {
namespace {

bool sameSelection(const std::optional<RuntimeEnvironmentSelection>& a,
                   const std::optional<RuntimeEnvironmentSelection>& b)
{
    if (a.has_value() != b.has_value()) return false;
    if (!a) return true;
    return a->bindingSetId == b->bindingSetId
        && a->revision == b->revision
        && a->runtimeProfileId == b->runtimeProfileId
        && a->nonSecretDigest == b->nonSecretDigest;
}

} // namespace

RuntimePackageLifecycle::RuntimePackageLifecycle(
    std::filesystem::path runtimeStoreRoot,
    RuntimeAdmissionTarget target)
    : m_admission(std::move(target))
    , m_store(runtimeStoreRoot)
    , m_environmentStore(runtimeStoreRoot)
    , m_activation(std::move(runtimeStoreRoot))
{
}

EnvironmentBindingResolutionResult RuntimePackageLifecycle::resolveEnvironment(
    const AdmittedRuntimePackage& package,
    const std::string& profileId,
    const std::filesystem::path& environmentBindingSetPath) const
{
    if (package.environmentRequirements.empty()) {
        return m_environmentResolver.resolveFile({}, {}, profileId);
    }

    if (!environmentBindingSetPath.empty()) {
        return m_environmentResolver.resolveFile(
            package.environmentRequirements,
            environmentBindingSetPath,
            profileId);
    }

    const auto current = m_environmentStore.current(profileId);
    if (current.status == EnvironmentBindingStoreStatus::Current) {
        return m_environmentResolver.resolveFile(
            package.environmentRequirements,
            current.path,
            profileId);
    }

    EnvironmentBindingResolutionResult result;
    if (current.status == EnvironmentBindingStoreStatus::NotFound) {
        result.diagnostics.push_back({
            "ENVIRONMENT_BINDING_SET_MISSING",
            "Runtime profile has no stored EnvironmentBindingSet",
            {}});
    } else {
        result.diagnostics.push_back({
            "ENVIRONMENT_BINDING_STORE_RECOVERY_REQUIRED",
            current.diagnostic.empty()
                ? "stored EnvironmentBindingSet cannot be trusted"
                : current.diagnostic,
            {}});
    }
    return result;
}

RuntimePackageLifecycleResult RuntimePackageLifecycle::admitAndActivate(
    const std::filesystem::path& packageRoot,
    const std::string& profileId,
    const std::filesystem::path& environmentBindingSetPath)
{
    const auto admitted = m_admission.admit(packageRoot);
    if (!admitted.admitted || !admitted.package) {
        RuntimePackageLifecycleResult result;
        result.status = RuntimePackageLifecycleStatus::Rejected;
        result.admissionDiagnostics = admitted.diagnostics;
        if (!admitted.diagnostics.empty()) result.diagnostic = admitted.diagnostics.front().message;
        return result;
    }
    return activateAdmitted(
        *admitted.package, profileId, environmentBindingSetPath, true);
}

RuntimePackageLifecycleResult RuntimePackageLifecycle::activateStored(
    const std::string& packageId,
    const std::string& packageDigest,
    const std::string& profileId,
    const std::filesystem::path& environmentBindingSetPath)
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
    return activateAdmitted(
        *admitted.package, profileId, environmentBindingSetPath, false);
}

RuntimePackageLifecycleResult RuntimePackageLifecycle::recoverActive(
    const std::filesystem::path& environmentBindingSetPath)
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

    const auto stored = m_store.resolve(
        state.active->packageId, state.active->packageDigest);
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

    const auto environment = resolveEnvironment(
        *admitted.package, state.profileId, environmentBindingSetPath);
    if (!environment.resolved) {
        result.status = RuntimePackageLifecycleStatus::RecoveryRequired;
        result.packageId = admitted.package->packageId;
        result.packageDigest = admitted.package->packageDigest;
        result.environmentDiagnostics = environment.diagnostics;
        result.diagnostic = environment.diagnostics.empty()
            ? "active package environment could not be resolved"
            : environment.diagnostics.front().message;
        return result;
    }

    const std::optional<ResolvedEnvironmentBindingSet> resolvedEnvironment =
        admitted.package->environmentRequirements.empty()
            ? std::nullopt
            : environment.bindingSet;
    const auto candidate = m_builder.build(
        *admitted.package, resolvedEnvironment);
    if (candidate.status != CandidateBuildStatus::ReadyInactive || !candidate.candidate) {
        result.status = RuntimePackageLifecycleStatus::RecoveryRequired;
        result.packageId = admitted.package->packageId;
        result.packageDigest = admitted.package->packageDigest;
        result.diagnostic = candidate.diagnostic;
        return result;
    }

    if (!sameSelection(candidate.candidate->environment, state.environment)) {
        result.status = RuntimePackageLifecycleStatus::RecoveryRequired;
        result.packageId = candidate.candidate->packageId;
        result.packageDigest = candidate.candidate->packageDigest;
        result.environment = candidate.candidate->environment;
        result.diagnostic =
            "site-local environment binding changed since activation; explicit reactivation required";
        return result;
    }

    result.status = RuntimePackageLifecycleStatus::ActiveRecovered;
    result.packageId = candidate.candidate->packageId;
    result.packageDigest = candidate.candidate->packageDigest;
    result.runtimeMarker = candidate.candidate->runtimeMarker;
    result.environment = candidate.candidate->environment;
    return result;
}

RuntimePackageLifecycleResult RuntimePackageLifecycle::activateAdmitted(
    const AdmittedRuntimePackage& package,
    const std::string& profileId,
    const std::filesystem::path& environmentBindingSetPath,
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

    const auto environment = resolveEnvironment(
        *candidatePackage, profileId, environmentBindingSetPath);
    if (!environment.resolved) {
        result.status = RuntimePackageLifecycleStatus::EnvironmentRejected;
        result.environmentDiagnostics = environment.diagnostics;
        result.diagnostic = environment.diagnostics.empty()
            ? "required site-local environment binding could not be resolved"
            : environment.diagnostics.front().message;
        return result;
    }

    const std::optional<ResolvedEnvironmentBindingSet> resolvedEnvironment =
        candidatePackage->environmentRequirements.empty()
            ? std::nullopt
            : environment.bindingSet;
    const auto candidate = m_builder.build(
        *candidatePackage, resolvedEnvironment);
    if (candidate.status != CandidateBuildStatus::ReadyInactive || !candidate.candidate) {
        result.status = RuntimePackageLifecycleStatus::CandidateFailed;
        result.diagnostic = candidate.diagnostic;
        return result;
    }

    const auto activated = m_activation.activate(
        *candidate.candidate, profileId);
    switch (activated.status) {
    case ActivationCommitStatus::Committed:
        result.status = RuntimePackageLifecycleStatus::Activated;
        result.runtimeMarker = candidate.candidate->runtimeMarker;
        result.environment = candidate.candidate->environment;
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
