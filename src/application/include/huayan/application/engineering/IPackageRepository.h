#pragma once

#include <huayan/domain/engineering/PackageModels.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>

#include <filesystem>
#include <functional>
#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

/// 发布包数据存储抽象
class IPackageRepository {
public:
    virtual ~IPackageRepository() = default;

    [[nodiscard]] virtual domain::engineering::RuntimePackage createPackage(
        const domain::engineering::RuntimePackage& pkg) = 0;

    [[nodiscard]] virtual domain::engineering::RuntimePackage savePackage(
        const domain::engineering::RuntimePackage& pkg,
        std::string_view baseVersion) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::RuntimePackage> getPackage(
        std::string_view packageId) const = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::RuntimePackage> findByIdempotencyKey(
        std::string_view idempotencyKey) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::RuntimePackage> listPackages() const = 0;

    virtual void saveBuildRecord(
        const domain::engineering::PackageBuildRecord& record) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::PackageBuildRecord> getBuildRecord(
        std::string_view buildId) const = 0;

    /// 将发布包文件导出到指定目录
    [[nodiscard]] virtual bool exportPackageTo(
        const domain::engineering::RuntimePackage& pkg,
        const std::filesystem::path& dir) = 0;

    /// 将原生正式目录包独占暂存、验证后发布到导出根下的相对路径。
    [[nodiscard]] virtual bool exportFormalDirectoryTo(
        const domain::engineering::RuntimePackage& pkg,
        const std::filesystem::path& relativePath,
        const std::function<bool(const std::filesystem::path&)>& validateCopy) = 0;
};

}  // namespace huayan::application::engineering
