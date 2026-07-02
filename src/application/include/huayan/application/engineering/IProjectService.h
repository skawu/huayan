#pragma once

#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectMetadata.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

/// 工程模型服务接口
/// 定义 hy-service-engineering-project 对外暴露的全部业务方法
class IProjectService {
public:
    virtual ~IProjectService() = default;

    // ── 工程生命周期 ──────────────────────────────────────

    /// 创建新工程
    [[nodiscard]] virtual domain::engineering::ProjectMetadata createProject(
        std::string_view name,
        std::string_view description,
        std::string_view createdBy) = 0;

    /// 获取工程元数据列表
    [[nodiscard]] virtual std::vector<domain::engineering::ProjectMetadata> listProjects() const = 0;

    /// 获取完整工程文档
    [[nodiscard]] virtual std::optional<domain::engineering::ProjectDocument> getProject(
        std::string_view projectId) const = 0;

    /// 更新工程模型
    [[nodiscard]] virtual domain::engineering::ProjectMetadata updateProjectModel(
        std::string_view projectId,
        const domain::engineering::ProjectModel& model,
        std::string_view changedBy,
        std::string_view changeSummary) = 0;

    /// 校验工程模型
    [[nodiscard]] virtual domain::engineering::ModelValidationResult validateProject(
        std::string_view projectId) const = 0;

    // ── 资产引用 ──────────────────────────────────────────

    /// 添加资产引用
    [[nodiscard]] virtual bool addAssetReference(
        std::string_view projectId,
        std::string_view assetId,
        std::string_view assetVersion,
        std::string_view packageId) = 0;

    /// 移除资产引用
    [[nodiscard]] virtual bool removeAssetReference(
        std::string_view projectId,
        std::string_view assetId) = 0;

    // ── 发布快照 ──────────────────────────────────────────

    /// 生成工程发布快照
    [[nodiscard]] virtual domain::engineering::ProjectSnapshot generateSnapshot(
        std::string_view projectId) = 0;

    /// 获取指定快照
    [[nodiscard]] virtual std::optional<domain::engineering::ProjectSnapshot> getSnapshot(
        std::string_view snapshotId) const = 0;

    // ── 归档 ──────────────────────────────────────────────

    /// 归档工程
    [[nodiscard]] virtual domain::engineering::ProjectMetadata archiveProject(
        std::string_view projectId) = 0;
};

}  // namespace huayan::application::engineering
