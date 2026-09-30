#include "RuntimePackageStore.h"

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <fstream>
#include <sstream>

namespace huayan::infrastructure::runtime {
namespace {

bool writeBytes(const std::filesystem::path& path, const std::string& bytes)
{
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    if (ec) return false;
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

std::string readAll(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) return {};
    return std::string(std::istreambuf_iterator<char>(in), {});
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
    if (package.packageId.empty() || package.packageDigest.size() != 64
        || package.packageRoot.empty()) {
        result.diagnostic = "admitted package identity/root is incomplete";
        return result;
    }

    const auto dir = packageDir(package.packageDigest);
    const auto artifact = dir / "artifact";
    const auto marker = dir / "committed.marker";
    result.packageRoot = artifact;

    // Idempotent fast path: only a durable matching marker makes an import visible.
    const auto existing = readAll(marker);
    if (!existing.empty()) {
        if (existing == markerBytes(package.packageId, package.packageDigest)
            && std::filesystem::is_directory(artifact)) {
            result.committed = true;
            return result;
        }
        result.diagnostic = "digest-addressed package store marker conflicts with requested identity";
        return result;
    }

    // A previous interrupted import without a marker is not authority and may be rebuilt.
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    ec.clear();
    std::filesystem::create_directories(artifact, ec);
    if (ec) {
        result.diagnostic = "cannot create package store artifact directory";
        return result;
    }

    if (!writeBytes(artifact / "manifest.json", package.manifestJson)
        || !writeBytes(artifact / "runtime-snapshot.json", package.runtimeSnapshotJson)) {
        result.diagnostic = "cannot persist canonical package metadata";
        std::filesystem::remove_all(dir, ec);
        return result;
    }

    for (const auto& [relativePath, expectedDigest] : package.entryDigests) {
        if (relativePath == "runtime-snapshot.json") continue;
        const auto source = package.packageRoot / std::filesystem::path(relativePath);
        const auto target = artifact / std::filesystem::path(relativePath);
        std::ifstream in(source, std::ios::binary);
        if (!in) {
            result.diagnostic = "cannot read admitted package entry during import: " + relativePath;
            std::filesystem::remove_all(dir, ec);
            return result;
        }
        const std::string bytes(std::istreambuf_iterator<char>(in), {});
        if (!writeBytes(target, bytes)
            || RuntimePackageAdmission::sha256Hex(bytes) != expectedDigest) {
            result.diagnostic = "package store copy verification failed: " + relativePath;
            std::filesystem::remove_all(dir, ec);
            return result;
        }
    }

    // Recheck snapshot bytes after copy before visibility is committed.
    if (RuntimePackageAdmission::sha256FileHex(artifact / "runtime-snapshot.json")
        != package.entryDigests.at("runtime-snapshot.json")) {
        result.diagnostic = "stored RuntimeSnapshot digest mismatch";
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
    if (packageId.empty() || packageDigest.size() != 64) return std::nullopt;
    const auto dir = packageDir(packageDigest);
    const auto marker = dir / "committed.marker";
    const auto artifact = dir / "artifact";
    if (readAll(marker) != markerBytes(packageId, packageDigest)
        || !std::filesystem::is_directory(artifact)) {
        return std::nullopt;
    }
    return artifact;
}

} // namespace huayan::infrastructure::runtime
