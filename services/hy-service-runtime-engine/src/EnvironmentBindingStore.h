#pragma once

#include "EnvironmentBindingResolver.h"

#include <cstdint>
#include <filesystem>
#include <string>

namespace huayan::infrastructure::runtime {

enum class EnvironmentBindingStoreStatus {
    Committed,
    Current,
    NotFound,
    RevisionConflict,
    Invalid,
    RecoveryRequired,
};

struct EnvironmentBindingStoreResult {
    EnvironmentBindingStoreStatus status{EnvironmentBindingStoreStatus::Invalid};
    std::filesystem::path path;
    std::uint64_t revision{0};
    std::string diagnostic;
};

/// Local Runtime-owned persistence for EnvironmentBindingSet.
/// Semantic parsing/resolution remains exclusively in EnvironmentBindingResolver;
/// this class only owns deterministic serialization, optimistic revision control
/// and atomic local persistence via PhysicalFileCommit.
class EnvironmentBindingStore final {
public:
    explicit EnvironmentBindingStore(std::filesystem::path runtimeConfigRoot);

    [[nodiscard]] EnvironmentBindingStoreResult current(
        const std::string& runtimeProfileId) const;

    /// expectedRevision = 0 means create-only. Existing revision must equal
    /// expectedRevision; new revision must be exactly expectedRevision + 1.
    [[nodiscard]] EnvironmentBindingStoreResult commit(
        const EnvironmentBindingSet& bindingSet,
        std::uint64_t expectedRevision);

    [[nodiscard]] std::filesystem::path pathForProfile(
        const std::string& runtimeProfileId) const;

private:
    std::filesystem::path m_root;
};

} // namespace huayan::infrastructure::runtime
