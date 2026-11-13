#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::engineering {

// ── 资产与资源引用（复用 AssetModels.h 已有类型） ────────

/// 发布包中引用的资产版本
struct PackageAssetVersionRef {
    std::string assetId;
    std::string assetVersion;
    std::string assetType;
    std::string status;         /// resolved | missing | version_conflict
};

/// 资源清单条目
struct ResourceManifestEntry {
    std::string resourceId;
    std::string resourceVersion;
    std::string usageType;
    std::string filePath;       /// 发布包内相对路径
    std::int64_t fileSize{0};
    std::string contentHash;
};

// ── 发布包模型 ──────────────────────────────────────────

/// 运行时发布包
struct RuntimePackage {
    std::string packageId;
    std::string packageVersion;
    std::string status{"built"};          /// built | failed | exported | archived
    std::string projectId;
    std::int64_t projectRevision{0};
    std::string snapshotId;
    std::string idempotencyKey;
    std::string contentHash;
    std::vector<PackageAssetVersionRef> assetRefs;
    std::vector<ResourceManifestEntry> resources;
    std::string modelBundleJson;          /// 冻结的模型 JSON
    std::string manifestJson;             /// 运行时 Manifest JSON
    std::string packageDigest;            /// native #2966 packageDigest (SHA-256 of integrity facts)
    std::string releaseBaselineId;        /// frozen content-complete ReleaseBaseline id (bl-<64hex>)
    std::string formalPackageDir;         /// on-disk formal directory package (manifest+snapshot+resources)
    std::string createdBy;
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
};

// ── 构建记录 ──────────────────────────────────────────

/// 发布包构建记录
struct PackageBuildRecord {
    std::string buildId;
    std::string packageId;
    std::string status;         /// building | built | failed
    std::string errorCode;
    std::string errorMessage;
    std::string idempotencyKey;
    std::int64_t startedAt{0};
    std::int64_t finishedAt{0};
};

// ── 校验结果 ──────────────────────────────────────────

/// 校验条目
struct PackageValidationItem {
    std::string severity;       /// blocker | error | warning
    std::string code;
    std::string message;
    std::string sourceId;
};

/// 发布包校验结果
struct PackageValidationResult {
    std::string packageId;
    bool passed{true};
    std::vector<PackageValidationItem> items;
    std::string summary;
};

// ── 构建结果 ──────────────────────────────────────────

/// 发布包构建结果
struct PackageBuildResult {
    std::string packageId;
    std::string packageVersion;
    std::string status;         /// built | failed
    std::string errorCode;
    std::string errorMessage;
    std::string contentHash;
    std::string packageDigest;   /// native #2966 packageDigest (mirrors RuntimePackage.packageDigest)
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
};

// ── 导出结果 ──────────────────────────────────────────

struct PackageExportResult {
    std::string packageId;
    std::string exportPath;
    std::int64_t exportedAt{0};
    bool success{false};
};

}  // namespace huayan::domain::engineering
