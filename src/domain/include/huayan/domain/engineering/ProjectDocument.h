#pragma once

#include <huayan/domain/engineering/EngineeringContent.h>
#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/ProjectMetadata.h>
#include <huayan/domain/engineering/ProjectModel.h>
#include <huayan/domain/engineering/ProjectRevision.h>
#include <huayan/domain/engineering/ReferenceSpec.h>
#include <huayan/domain/engineering/RevisionEnvelope.h>

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace huayan::domain::engineering {

/// 与资产包或模板的引用关系（保留：兼容既有 Qt/Legacy/Service 代码路径）
struct AssetReferenceItem {
    std::string assetId;
    std::string assetVersion;
    std::string packageId;
};

/// 与部署配置的引用（保留：兼容既有代码路径）
struct DeploymentProfileRef {
    std::string profileId;
    std::string profileVersion;
};

/// 工程事实源——canonical ProjectDocument 1.0.0（TD-03 WBS-01 §7 envelopes）
///
/// 7 envelopes：schemaVersion/metadata/revision/content REQUIRED；
/// references/validation/extensions OPTIONAL。
///
/// canonical writer 仅输出上述 7 个 envelope；任何 legacy/compat 扁平字段
/// （model/assetReferences/deploymentProfileRef/revisions/revisionNumber）
/// 不构成 canonical persisted root 的第二事实源。
struct ProjectDocument {
    // ── canonical 1.0.0 envelopes ──
    std::string schemaVersion{"1.0.0"};                    /// REQUIRED；writer 严格写 "1.0.0"
    ProjectMetadata metadata;                              /// REQUIRED（仅持 #2199 冻结字段）
    RevisionEnvelope revision;                             /// REQUIRED
    EngineeringContent content;                            /// REQUIRED（12 domain slots）
    std::vector<ReferenceSpec> references;                 /// OPTIONAL：EXTERNAL 版本化依赖唯一 owner
    std::optional<ModelValidationResult> validation;       /// OPTIONAL：当前修订校验结果
    // OPTIONAL：namespaced opaque 扩展。value 以 JSON 文本保存（任意 JSON value 类型），
    // 由 canonical reader/writer 经 RapidJSON DOM 保持 round-trip 类型不丢失（R6）。
    std::map<std::string, std::string> extensions;

    // ── 兼容镜像（保留，不进入 canonical 序列化）──
    ProjectModel model;
    std::vector<AssetReferenceItem> assetReferences;
    DeploymentProfileRef deploymentProfileRef;
    std::vector<ProjectRevision> revisions;
    int64_t revisionNumber{0};
};

/// 是否为有效工程文档（canonical：metadata.id 为合法 CanonicalId 且 name 非空）
[[nodiscard]] inline bool isValidProjectDocument(const ProjectDocument& doc) noexcept
{
    return isCanonicalId(doc.metadata.id.value)
        && !doc.metadata.name.empty()
        && doc.schemaVersion == "1.0.0";
}

}  // namespace huayan::domain::engineering
