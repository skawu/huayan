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
/// 为保持既有 Qt/Legacy/Service 代码编译与运行，旧的扁平字段
/// （model/assetReferences/deploymentProfileRef/revisions/revisionNumber）
/// 继续保留作为内存兼容镜像，并由 standard C++ writer 在序列化时按
/// WBS-02 M1~M8 映射到 canonical `content`/`references`。reader 反向 round-trip。
struct ProjectDocument {
    // ── canonical 1.0.0 envelopes ──
    std::string schemaVersion{"1.0.0"};                    /// REQUIRED；writer 严格写 "1.0.0"
    ProjectMetadata metadata;                              /// REQUIRED
    RevisionEnvelope revision;                             /// REQUIRED
    EngineeringContent content;                            /// REQUIRED（12 domain slots）
    std::vector<ReferenceSpec> references;                 /// OPTIONAL：EXTERNAL 版本化依赖唯一 owner
    std::optional<ModelValidationResult> validation;       /// OPTIONAL：当前修订校验结果
    std::map<std::string, std::string> extensions;         /// OPTIONAL：namespaced opaque 扩展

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
