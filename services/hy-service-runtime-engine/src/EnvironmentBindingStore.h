#pragma once

#include "EnvironmentBindingResolver.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace huayan::infrastructure::runtime {

enum class EnvironmentBindingStoreStatus {
    Committed,
    Loaded,
    NotFound,
    RevisionConflict,
    Invalid,
    RecoveryRequired,
};

struct EnvironmentBindingStoreResult {
    EnvironmentBindingStoreStatus status{EnvironmentBindingStoreStatus::Invalid};
    std::optional<EnvironmentBindingSet> bindingSet;
    std::string diagnostic;
};

/// Local Runtime-owned persistence for EnvironmentBindingSet.
/// Uses the repository's single PhysicalFileCommit primitive; edits are
/// optimistic by exact expected revision so two writers cannot silently
/// overwrite each other's site configuration.
class EnvironmentBindingStore final {
public:
    explicit EnvironmentBindingStore(std::filesystem::path runtimeConfigRoot);

    [[nodiscard]] EnvironmentBindingStoreResult load(
        const std::string& runtimeProfileId) const;

    /// expectedRevision = 0 means create-only. Existing revision must equal
    /// expectedRevision; committed revision must be expectedRevision + 1.
    [[nodiscard]] EnvironmentBindingStoreResult commit(
        EnvironmentBindingSet bindingSet,
        std::uint64_t expectedRevision);

    [[nodiscard]] std::filesystem::path pathForProfile(
        const std::string& runtimeProfileId) const;

private:
    std::filesystem::path m_root;
};

} // namespace huayan::infrastructure::runtime
