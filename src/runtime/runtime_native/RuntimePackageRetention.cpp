#include "RuntimePackageRetention.h"

#include "RuntimePackageAdmission.h"
#include "PackageDirectoryCommit.h"

#include <chrono>
#include <system_error>

namespace huayan::infrastructure::runtime {
namespace {

bool isDigest(const std::string& value)
{
    if (value.size() != 64) {
        return false;
    }
    for (const char c : value) {
        const bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!hex) {
            return false;
        }
    }
    return true;
}

RetainedPackageResult admitIdentity(const std::filesystem::path& root,
                                    const std::string& expectedPackageId,
                                    const std::string& expectedPackageDigest)
{
    RetainedPackageResult result;
    const auto admitted = RuntimePackageAdmission().admit(root);
    if (!admitted.admitted || !admitted.package) {
        result.error = "retained package admission rejected";
        for (const auto& diagnostic : admitted.diagnostics) {
            result.error += " [" + diagnostic.code + ": " + diagnostic.message + "]";
        }
        return result;
    }

    const auto& package = *admitted.package;
    if (package.packageId != expectedPackageId
        || package.packageDigest != expectedPackageDigest) {
        result.error = "retained package identity mismatch: expected "
            + expectedPackageId + "/" + expectedPackageDigest + " but admitted "
            + package.packageId + "/" + package.packageDigest;
        return result;
    }

    result.ok = true;
    result.packageId = package.packageId;
    result.packageDigest = package.packageDigest;
    result.packageRoot = root;
    return result;
}

} // namespace

RuntimePackageRetention::RuntimePackageRetention(std::filesystem::path storeRoot)
    : m_root(std::move(storeRoot))
{
}

RetainedPackageResult RuntimePackageRetention::retain(
    const std::filesystem::path& sourceRoot,
    const std::string& expectedPackageId,
    const std::string& expectedPackageDigest) const
{
    RetainedPackageResult result;
    if (!isDigest(expectedPackageDigest)) {
        result.error = "invalid package digest for retention";
        return result;
    }

    // Prove the source identity before copying; retention never launders an
    // unadmitted directory into a stored candidate.
    const auto source = admitIdentity(sourceRoot, expectedPackageId, expectedPackageDigest);
    if (!source.ok) {
        result.error = "source " + source.error;
        return result;
    }

    std::error_code ec;
    const auto packagesRoot = m_root / "packages";
    std::filesystem::create_directories(packagesRoot, ec);
    if (ec) {
        result.error = "create retained packages root: " + ec.message();
        return result;
    }

    const auto finalRoot = packagesRoot / expectedPackageDigest;
    if (std::filesystem::exists(finalRoot, ec)) {
        const auto existing = admitIdentity(finalRoot, expectedPackageId, expectedPackageDigest);
        if (!existing.ok) {
            result.error = "existing retained path " + existing.error;
            return result;
        }
        return existing;
    }

    if (ec) {
        result.error = "inspect retained target: " + ec.message();
        return result;
    }
    const auto seed = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto stageRoot = packagesRoot / (".stage-" + std::to_string(seed));
    OwnedPackageStage stage(stageRoot, ec);
    if (ec) {
        result.error = "acquire retention staging: " + ec.message();
        return result;
    }

    std::filesystem::copy(sourceRoot, stageRoot,
                          std::filesystem::copy_options::recursive
                              | std::filesystem::copy_options::copy_symlinks, ec);
    if (ec) {
        result.error = "copy package into retention: " + ec.message();
        return result;
    }

    const auto staged = admitIdentity(stageRoot, expectedPackageId, expectedPackageDigest);
    if (!staged.ok) {
        result.error = "staged " + staged.error;
        return result;
    }

    ec = renameDirectoryNoReplace(stageRoot, finalRoot);
    if (ec) {
        // Only reuse an independently admitted exact identity; never replace it.
        std::error_code inspectError;
        if (std::filesystem::exists(finalRoot, inspectError) && !inspectError) {
            const auto concurrent = admitIdentity(finalRoot, expectedPackageId, expectedPackageDigest);
            if (concurrent.ok) return concurrent;
            result.error = "concurrent retained path " + concurrent.error;
            return result;
        }
        result.error = "publish retained package: " + ec.message();
        return result;
    }
    stage.release();

    return admitIdentity(finalRoot, expectedPackageId, expectedPackageDigest);
}

RetainedPackageResult RuntimePackageRetention::recover(
    const std::string& expectedPackageId,
    const std::string& expectedPackageDigest) const
{
    RetainedPackageResult result;
    if (!isDigest(expectedPackageDigest)) {
        result.error = "invalid package digest for recovery";
        return result;
    }
    const auto retainedRoot = m_root / "packages" / expectedPackageDigest;
    std::error_code ec;
    if (!std::filesystem::exists(retainedRoot, ec) || ec) {
        result.error = "retained package is missing for digest " + expectedPackageDigest;
        return result;
    }
    return admitIdentity(retainedRoot, expectedPackageId, expectedPackageDigest);
}

} // namespace huayan::infrastructure::runtime
