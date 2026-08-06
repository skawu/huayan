#pragma once

// 薄转发：唯一正式 AssetPackage 校验实现在 src/infrastructure。
//
// 历史（AT-03 唯一化）：#1166 的包校验实现已提炼为生产唯一模块
// （AssetPackageReader.h + AssetPackageSource.h）。本文件不再保留任何
// 解析、摘要或校验逻辑，只提供 delegate 到正式实现的兼容入口。

#include <huayan/application/assets/AssetPackageQuery.h>
#include <huayan/application/assets/AssetTypes.h>
#include <huayan/infrastructure/assets/AssetPackageReader.h>
#include <huayan/infrastructure/assets/AssetPackageSource.h>

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace huayan::tests::assets {

using ::huayan::application::assets::AssetKind;
using ::huayan::application::assets::AssetLoadErrorCode;
using ::huayan::application::assets::AssetLoadState;
using ::huayan::application::assets::AssetPackageProjection;
using ::huayan::application::assets::AssetPackageReadOptions;
using ::huayan::application::assets::AssetProjection;

// 兼容旧错误类型（delegate 到正式错误码）
class AssetPackageError : public std::runtime_error {
public:
    explicit AssetPackageError(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

struct AssetKey {
    std::string id;
    std::string version;
    [[nodiscard]] std::string str() const { return id + "@" + version; }
    friend bool operator<(const AssetKey& lhs, const AssetKey& rhs)
    {
        return lhs.id == rhs.id ? lhs.version < rhs.version : lhs.id < rhs.id;
    }
    friend bool operator==(const AssetKey& lhs, const AssetKey& rhs)
    {
        return lhs.id == rhs.id && lhs.version == rhs.version;
    }
};

struct LoadedAsset {
    AssetKey key;
    std::string kind;
    std::string relativePath;
    std::string sha256;
};

struct AssetPackageReport {
    std::string id;
    std::string version;
    std::string kind;
    std::string source;
    std::string license;
    bool readOnly = false;
    bool offline = false;
    std::string contentDigest;
    std::vector<LoadedAsset> assets;
    std::size_t planCount = 0;
};

namespace detail {
// 路径解析委托：通过 FileSystemAssetPackageSource 与正式校验器完成安全校验。
[[nodiscard]] inline std::filesystem::path resolvePackagePath(
    const std::filesystem::path& packageRoot, const std::string& relative)
{
    if (relative.empty()) {
        throw AssetPackageError("package entry path must be a non-empty string");
    }
    // 委托正式安全路径校验
    if (!huayan::infrastructure::assets::detail::isSafeRelativePath(relative)) {
        throw AssetPackageError("package entry escapes package root: " + relative);
    }
    const auto candidate = std::filesystem::weakly_canonical(packageRoot / relative);
    const auto normalizedRoot = std::filesystem::weakly_canonical(packageRoot);
    auto rootIt = normalizedRoot.begin();
    auto candidateIt = candidate.begin();
    for (; rootIt != normalizedRoot.end(); ++rootIt, ++candidateIt) {
        if (candidateIt == candidate.end() || *candidateIt != *rootIt) {
            throw AssetPackageError("package entry escapes package root: " + relative);
        }
    }
    return candidate;
}
}  // namespace detail

// 兼容旧入口：委托到唯一正式校验器 readAssetPackage。
[[nodiscard]] inline AssetPackageReport validatePackage(const std::filesystem::path& packageRoot)
{
    huayan::infrastructure::assets::FileSystemAssetPackageSource source(packageRoot);

    // 读取 catalog 顶层 id/version（委托正式 JSON 解析）
    auto catalogRaw = source.readFile("catalog.json");
    if (!catalogRaw.has_value()) {
        throw AssetPackageError("missing catalog.json in " + packageRoot.generic_string());
    }
    std::string pkgId;
    std::string pkgVersion;
    try {
        auto cat = huayan::infrastructure::assets::json::parseJson(*catalogRaw);
        if (cat.isObject()) {
            if (auto* v = cat.find("id"); v != nullptr && v->isString()) pkgId = v->asString();
            if (auto* v = cat.find("version"); v != nullptr && v->isString()) pkgVersion = v->asString();
        }
    } catch (const std::exception& e) {
        throw AssetPackageError(std::string("catalog.json: ") + e.what());
    }

    AssetPackageReadOptions options;
    const AssetPackageProjection proj = huayan::infrastructure::assets::readAssetPackage(
        pkgId, pkgVersion, source, options);

    if (proj.errorCode != AssetLoadErrorCode::None) {
        throw AssetPackageError(proj.errorMessage);
    }

    AssetPackageReport report;
    report.id = proj.packageId;
    report.version = proj.packageVersion;
    report.kind = "builtin-asset-package";
    report.source = "installation";
    report.license = proj.license;
    report.readOnly = proj.readOnly;
    report.offline = proj.offline;
    report.contentDigest = proj.packageDigest;
    for (const auto& [key, p] : proj.assets) {
        (void)key;
        LoadedAsset a;
        a.key.id = p.id;
        a.key.version = p.version;
        a.kind = std::string(huayan::application::assets::toString(p.kind));
        a.relativePath = key;
        a.sha256 = p.contentDigest;
        report.assets.push_back(std::move(a));
    }
    return report;
}

}  // namespace huayan::tests::assets
