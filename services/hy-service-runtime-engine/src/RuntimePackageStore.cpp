#include "RuntimePackageStore.h"
#include "RuntimePersistentStateRead.h"

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace huayan::infrastructure::runtime {
namespace {

// Package identity is already carried in a manifest capped at 1 MiB. Leave
// room for the exact digest and line separators, but no unbounded marker IO.
constexpr std::uintmax_t kMaxPackageMarkerBytes = 1024 * 1024 + 128;

bool isLowerSha256(std::string_view value)
{
    return value.size() == 64
        && std::all_of(value.begin(), value.end(), [](unsigned char c) {
               return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
           });
}

bool durableWrite(const std::filesystem::path& path,
                  const std::string& bytes,
                  std::string& diagnostic)
{
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    if (ec) {
        diagnostic = "cannot create package entry parent directory";
        return false;
    }

    const auto physical = huayan::infrastructure::storage::commitFileAtomically(path, bytes);
    using huayan::infrastructure::storage::PhysicalCommitStatus;
    if (physical.status != PhysicalCommitStatus::Committed) {
        diagnostic = physical.detail.empty()
            ? "package entry was not definitely committed"
            : physical.detail;
        return false;
    }
    return true;
}

std::string markerBytes(const std::string& packageId, const std::string& digest)
{
    return packageId + "\n" + digest + "\n";
}

} // namespace

RuntimePackageStore::RuntimePackageStore(std::filesystem::path runtimeStoreRoot)
    : m_packagesRoot(std::move(runtimeStoreRoot) / "packages")
{
    std::error_code ec;
    std::filesystem::create_directories(m_packagesRoot, ec);
}

std::filesystem::path RuntimePackageStore::packageDir(const std::string& digest) const
{
    return m_packagesRoot / digest;
}

RuntimePackageStoreResult RuntimePackageStore::commit(
    const AdmittedRuntimePackage& package)
{
    RuntimePackageStoreResult result;
    if (package.packageId.empty() || !isLowerSha256(package.packageDigest)
        || package.packageRoot.empty()) {
        result.diagnostic = "admitted package identity/root is incomplete";
        return result;
    }
    const auto snapshotDigest = package.entryDigests.find("runtime-snapshot.json");
    if (snapshotDigest == package.entryDigests.end()
        || !isLowerSha256(snapshotDigest->second)) {
        result.diagnostic = "admitted package lacks RuntimeSnapshot digest";
        return result;
    }

    const auto dir = packageDir(package.packageDigest);
    const auto artifact = dir / "artifact";
    const auto marker = dir / "committed.marker";
    result.packageRoot = artifact;

    // A marker that exists but cannot be read is NOT the same as a missing
    // marker. In particular, never remove a previously committed directory
    // because an oversized/corrupt marker was read as an empty string.
    std::error_code ec;
    const bool markerSymlink = std::filesystem::is_symlink(marker, ec);
    if (ec || markerSymlink) {
        result.diagnostic = "digest-addressed package store marker is unsafe or inaccessible";
        return result;
    }
    const bool markerExists = std::filesystem::exists(marker, ec);
    if (ec) {
        result.diagnostic = "cannot determine digest-addressed package store marker existence";
        return result;
    }
    if (markerExists) {
        const auto existing = readBoundedPersistentState(
            marker, kMaxPackageMarkerBytes);
        if (existing
            && *existing == markerBytes(package.packageId, package.packageDigest)
            && std::filesystem::is_directory(artifact)
            && !std::filesystem::is_symlink(artifact)) {
            result.committed = true;
            return result;
        }
        result.diagnostic =
            "digest-addressed package store marker is invalid or conflicts with requested identity";
        return result;
    }

    std::filesystem::remove_all(dir, ec);
    ec.clear();
    std::filesystem::create_directories(artifact, ec);
    if (ec) {
        result.diagnostic = "cannot create package store artifact directory";
        return result;
    }

    if (!durableWrite(artifact / "manifest.json", package.manifestJson, result.diagnostic)
        || !durableWrite(artifact / "runtime-snapshot.json",
                         package.runtimeSnapshotJson, result.diagnostic)) {
        std::filesystem::remove_all(dir, ec);
        return result;
    }

    for (const auto& [relativePath, expectedDigest] : package.entryDigests) {
        if (relativePath == "runtime-snapshot.json") continue;
        if (!isLowerSha256(expectedDigest)) {
            result.diagnostic = "admitted package entry digest is invalid: " + relativePath;
            std::filesystem::remove_all(dir, ec);
            return result;
        }
        const auto source = package.packageRoot / std::filesystem::path(relativePath);
        const auto target = artifact / std::filesystem::path(relativePath);
        std::ifstream in(source, std::ios::binary);
        if (!in) {
            result.diagnostic = "cannot read admitted package entry during import: " + relativePath;
            std::filesystem::remove_all(dir, ec);
            return result;
        }
        const std::string bytes(std::istreambuf_iterator<char>(in), {});
        if (RuntimePackageAdmission::sha256Hex(bytes) != expectedDigest
            || !durableWrite(target, bytes, result.diagnostic)) {
            if (result.diagnostic.empty()) {
                result.diagnostic = "package store copy verification failed: " + relativePath;
            }
            std::filesystem::remove_all(dir, ec);
            return result;
        }
    }

    try {
        if (RuntimePackageAdmission::sha256FileHex(artifact / "runtime-snapshot.json")
            != snapshotDigest->second) {
            result.diagnostic = "stored RuntimeSnapshot digest mismatch";
            std::filesystem::remove_all(dir, ec);
            return result;
        }
    } catch (const std::exception& ex) {
        result.diagnostic = std::string("stored RuntimeSnapshot verification failed: ") + ex.what();
        std::filesystem::remove_all(dir, ec);
        return result;
    }

    const auto physical = huayan::infrastructure::storage::commitFileAtomically(
        marker, markerBytes(package.packageId, package.packageDigest));
    using huayan::infrastructure::storage::PhysicalCommitStatus;
    if (physical.status != PhysicalCommitStatus::Committed) {
        result.diagnostic = physical.detail.empty()
            ? "package store commit marker was not definitely committed"
            : physical.detail;
        return result;
    }

    result.committed = true;
    return result;
}

std::optional<std::filesystem::path> RuntimePackageStore::resolve(
    const std::string& packageId,
    const std::string& packageDigest) const
{
    if (packageId.empty() || !isLowerSha256(packageDigest)) return std::nullopt;
    const auto dir = packageDir(packageDigest);
    const auto marker = dir / "committed.marker";
    const auto artifact = dir / "artifact";
    const auto markerContents = readBoundedPersistentState(
        marker, kMaxPackageMarkerBytes);
    if (!markerContents || *markerContents != markerBytes(packageId, packageDigest)
        || !std::filesystem::is_directory(artifact)
        || std::filesystem::is_symlink(artifact)) {
        return std::nullopt;
    }
    return artifact;
}

} // namespace huayan::infrastructure::runtime
