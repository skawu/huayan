#pragma once

#include "RuntimePackageAdmission.h"

#include <filesystem>
#include <optional>
#include <string>

namespace huayan::infrastructure::runtime {

struct RuntimePackageStoreResult {
    bool committed{false};
    std::filesystem::path packageRoot;
    std::string diagnostic;
};

/// Durable local store for already-admitted immutable RuntimePackage bytes.
/// Layout is digest-addressed; a package becomes visible only after a separate
/// atomic commit marker is durable. Partial imports are never returned.
class RuntimePackageStore final {
public:
    explicit RuntimePackageStore(std::filesystem::path runtimeStoreRoot);

    [[nodiscard]] RuntimePackageStoreResult commit(
        const AdmittedRuntimePackage& package);

    [[nodiscard]] std::optional<std::filesystem::path> resolve(
        const std::string& packageId,
        const std::string& packageDigest) const;

private:
    std::filesystem::path packageDir(const std::string& digest) const;
    std::filesystem::path m_packagesRoot;
};

} // namespace huayan::infrastructure::runtime
