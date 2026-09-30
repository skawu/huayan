#pragma once

#include "RuntimePackageAdmission.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace huayan::infrastructure::runtime {

enum class CandidateBuildStatus {
    ReadyInactive,
    Failed,
};

struct RuntimeCandidate {
    std::string packageId;
    std::string packageDigest;
    std::string snapshotId;
    std::string runtimeMarker;
};

struct CandidateBuildResult {
    CandidateBuildStatus status{CandidateBuildStatus::Failed};
    std::optional<RuntimeCandidate> candidate;
    std::string diagnostic;
};

/// Deterministic local construction seam. It never mutates active selection.
class RuntimeCandidateBuilder final {
public:
    [[nodiscard]] CandidateBuildResult build(
        const AdmittedRuntimePackage& package) const;

    /// Test-only deterministic fault seam for P5. Default false.
    void setFailForTest(bool value) noexcept { m_failForTest = value; }

private:
    bool m_failForTest{false};
};

struct ActivePackageIdentity {
    std::string packageId;
    std::string packageDigest;
};

struct RuntimeActivationState {
    std::string profileId;
    std::optional<ActivePackageIdentity> active;
    std::optional<ActivePackageIdentity> previous;
    std::uint64_t generation{0};
    std::string environmentBindingId;
};

enum class ActivationCommitStatus {
    Committed,
    PreCommitFailed,
    RecoveryRequired,
};

struct ActivationCommitResult {
    ActivationCommitStatus status{ActivationCommitStatus::PreCommitFailed};
    RuntimeActivationState observedState;
    std::string diagnostic;
};

/// Owns the tiny durable `activation-state.json` selection record.
/// The package bytes remain immutable elsewhere; this class never edits them.
class RuntimeActivationStore final {
public:
    explicit RuntimeActivationStore(std::filesystem::path runtimeStoreRoot);

    [[nodiscard]] RuntimeActivationState state() const { return m_state; }
    [[nodiscard]] bool recoveryRequired() const noexcept { return m_recoveryRequired; }

    /// Read durable selection. Missing file => clean no-active state.
    /// Malformed/ambiguous file => false and RecoveryRequired.
    [[nodiscard]] bool recover(std::string* diagnostic = nullptr);

    /// Commit candidate selection. In-memory publication by the caller is legal
    /// only after status == Committed.
    [[nodiscard]] ActivationCommitResult activate(
        const RuntimeCandidate& candidate,
        const std::string& profileId,
        const std::string& environmentBindingId);

private:
    std::filesystem::path m_root;
    std::filesystem::path m_statePath;
    RuntimeActivationState m_state;
    bool m_recoveryRequired{false};
};

} // namespace huayan::infrastructure::runtime
