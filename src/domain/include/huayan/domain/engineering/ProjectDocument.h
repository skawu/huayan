#pragma once

#include <huayan/domain/engineering/ProjectMetadata.h>
#include <huayan/domain/engineering/ProjectModel.h>
#include <huayan/domain/engineering/ProjectRevision.h>

#include <string>
#include <vector>

namespace huayan::domain::engineering {

/// 与资产包或模板的引用关系
struct AssetReferenceItem {
    std::string assetId;
    std::string assetVersion;
    std::string packageId;
};

/// 与部署配置的引用
struct DeploymentProfileRef {
    std::string profileId;
    std::string profileVersion;
};

/// 工程事实源——保存当前工程完整信息
struct ProjectDocument {
    ProjectMetadata metadata;
    ProjectModel model;
    std::vector<AssetReferenceItem> assetReferences;
    DeploymentProfileRef deploymentProfileRef;
    std::vector<ProjectRevision> revisions;
    int64_t revisionNumber{0};
};

/// 是否为有效工程文档（工程已创建且有必需字段）
[[nodiscard]] inline bool isValidProjectDocument(const ProjectDocument& doc) noexcept
{
    return !doc.metadata.id.value.empty()
        && !doc.metadata.name.empty()
        && doc.revisionNumber >= 0;
}

}  // namespace huayan::domain::engineering
