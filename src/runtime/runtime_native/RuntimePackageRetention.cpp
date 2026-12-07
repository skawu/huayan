#include "RuntimePackageRetention.h"

#include "RuntimePackageAdmission.h"

#include <chrono>
#include <random>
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

    const auto seed = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto stageRoot = packagesRoot / (".stage-" + std::to_string(seed));
    const auto cleanup = [&stageRoot]() {
        std::error_code ignored;
        std::filesystem::remove_all(stageRoot, ignored);
    };

    std::filesystem::copy(sourceRoot, stageRoot,
                          std::filesystem::copy_options::recursive, ec);
    if (ec) {
        cleanup();
        result.error = "copy package into retention: " + ec.message();
        return result;
    }

    const auto staged = admitIdentity(stageRoot, expectedPackageId, expectedPackageDigest);
    if (!staged.ok) {
        cleanup();
        result.error = "staged " + staged.error;
        return result;
    }

    std::filesystem::rename(stageRoot, finalRoot, ec);
    if (ec) {
        // Another writer may have completed the same digest path. Re-check it
        // instead of overwriting; identity must still match exactly.
        if (std::filesystem::exists(finalRoot, ec)) {
            cleanup();
            const auto concurrent = admitIdentity(finalRoot, expectedPackageId, expectedPackageDigest);
            if (concurrent.ok) {
                return concurrent;
            }
            result.error = "concurrent retained path " + concurrent.error;
            return result;
        }
        cleanup();
        result.error = "publish retained package: " + ec.message();
        return result;
    }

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
