#pragma once

#include <huayan/application/engineering/IPackageRepository.h>

#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>

namespace huayan::infrastructure::engineering {

class PackageRepository final : public application::engineering::IPackageRepository {
public:
    explicit PackageRepository(std::filesystem::path storageRoot,
                                std::filesystem::path exportRoot);
    ~PackageRepository() override = default;

    // ── IPackageRepository ──────────────────────────────────

    domain::engineering::RuntimePackage createPackage(
        const domain::engineering::RuntimePackage& pkg) override;

    domain::engineering::RuntimePackage savePackage(
        const domain::engineering::RuntimePackage& pkg,
        std::string_view baseVersion) override;

    std::optional<domain::engineering::RuntimePackage> getPackage(
        std::string_view packageId) const override;

    std::optional<domain::engineering::RuntimePackage> findByIdempotencyKey(
        std::string_view idempotencyKey) const override;

    std::vector<domain::engineering::RuntimePackage> listPackages() const override;

    void saveBuildRecord(
        const domain::engineering::PackageBuildRecord& record) override;

    std::optional<domain::engineering::PackageBuildRecord> getBuildRecord(
        std::string_view buildId) const override;

    bool exportPackageTo(const domain::engineering::RuntimePackage& pkg,
                         const std::filesystem::path& dir) override;

    bool exportFormalDirectoryTo(
        const domain::engineering::RuntimePackage& pkg,
        const std::filesystem::path& relativePath,
        const std::function<bool(const std::filesystem::path&)>& validateCopy) override;

    // ── 公开 JSON 工具 ─────────────────────────────────────

    static std::string escapeJson(const std::string& value);
    static std::string unescapeJson(const std::string& value);

    /// 创建导出目录并写入文件
private:
    std::filesystem::path m_storageRoot;
    std::filesystem::path m_exportRoot;
    std::unordered_map<std::string, domain::engineering::RuntimePackage> m_packages;
    std::unordered_map<std::string, domain::engineering::PackageBuildRecord> m_buildRecords;

    mutable std::mutex m_mutex;

    void loadFromDisk();
    void flushPackage(const domain::engineering::RuntimePackage& pkg) const;
    void flushBuildRecord(const domain::engineering::PackageBuildRecord& record) const;
    void atomicWrite(const std::filesystem::path& path, const std::string& content) const;

    std::filesystem::path packageDir(std::string_view packageId) const;
    std::filesystem::path packageJsonPath(std::string_view packageId) const;
    std::filesystem::path manifestJsonPath(std::string_view packageId) const;
    std::filesystem::path modelBundlePath(std::string_view packageId) const;
    std::filesystem::path resourceManifestPath(std::string_view packageId) const;
    std::filesystem::path buildRecordPath(std::string_view packageId) const;
    std::filesystem::path buildRecordIndexPath() const;

    static std::string serializePackage(const domain::engineering::RuntimePackage& pkg);
    static domain::engineering::RuntimePackage deserializePackage(const std::string& json);
    static std::string serializeBuildRecord(const domain::engineering::PackageBuildRecord& r);
    static domain::engineering::PackageBuildRecord deserializeBuildRecord(const std::string& json);
};

}  // namespace huayan::infrastructure::engineering
