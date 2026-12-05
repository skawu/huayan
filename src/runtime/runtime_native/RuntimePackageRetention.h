#pragma once

#include <filesystem>
#include <string>

namespace huayan::infrastructure::runtime {

struct RetainedPackageResult {
    bool ok{false};
    std::string packageId;
    std::string packageDigest;
    std::filesystem::path packageRoot;
    std::string error;
};

/// Stable, digest-addressed retention of an already admitted formal package.
/// Every copy is re-admitted through the SAME native RuntimePackageAdmission
/// before it can be used; a directory name is never treated as identity proof.
class RuntimePackageRetention final {
public:
    explicit RuntimePackageRetention(std::filesystem::path storeRoot);

    /// Copy an admitted source package into the store, re-admit the copy and
    /// require exact packageId/packageDigest equality with the source identity.
    [[nodiscard]] RetainedPackageResult retain(
        const std::filesystem::path& sourceRoot,
        const std::string& expectedPackageId,
        const std::string& expectedPackageDigest) const;

    /// Re-admit a previously retained digest path and require exact identity.
    [[nodiscard]] RetainedPackageResult recover(
        const std::string& expectedPackageId,
        const std::string& expectedPackageDigest) const;

private:
    std::filesystem::path m_root;
};

} // namespace huayan::infrastructure::runtime
