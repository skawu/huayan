#pragma once

#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

/// 工程数据存储抽象
/// 本服务私有数据通过此接口访问，外部服务不得直接访问存储
class IProjectRepository {
public:
    virtual ~IProjectRepository() = default;

    /// 创建工程并返回其元数据
    [[nodiscard]] virtual domain::engineering::ProjectMetadata createProject(
        const domain::engineering::ProjectDocument& doc) = 0;

    /// 按 ID 获取工程文档
    [[nodiscard]] virtual std::optional<domain::engineering::ProjectDocument> getProject(
        std::string_view projectId) const = 0;

    /// 列出所有工程（仅元数据）
    [[nodiscard]] virtual std::vector<domain::engineering::ProjectMetadata> listProjects() const = 0;

    /// 保存工程模型（增量更新），返回新的修订号
    [[nodiscard]] virtual int64_t saveProjectModel(
        std::string_view projectId,
        const domain::engineering::ProjectModel& model,
        std::string_view changedBy,
        std::string_view changeSummary) = 0;

    /// 保存完整工程文档
    [[nodiscard]] virtual bool saveProjectDocument(
        const domain::engineering::ProjectDocument& doc) = 0;

    /// 获取工程修订历史
    [[nodiscard]] virtual std::vector<domain::engineering::ProjectRevision> getRevisions(
        std::string_view projectId) const = 0;

    /// 保存校验结果
    virtual void saveValidationResult(
        std::string_view projectId,
        const domain::engineering::ModelValidationResult& result) = 0;

    /// 获取最近一次校验结果
    [[nodiscard]] virtual std::optional<domain::engineering::ModelValidationResult> getValidationResult(
        std::string_view projectId) const = 0;

    /// 生成并保存发布快照
    [[nodiscard]] virtual domain::engineering::ProjectSnapshot generateSnapshot(
        std::string_view projectId) = 0;

    /// 获取指定快照
    [[nodiscard]] virtual std::optional<domain::engineering::ProjectSnapshot> getSnapshot(
        std::string_view snapshotId) const = 0;

    /// 归档工程
    [[nodiscard]] virtual bool archiveProject(std::string_view projectId) = 0;

    /// 删除工程（软删除 / 归档标记）
    [[nodiscard]] virtual bool deleteProject(std::string_view projectId) = 0;
};

}  // namespace huayan::application::engineering
