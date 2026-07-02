#pragma once

#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

/// 工程数据存储抽象
class IProjectRepository {
public:
    virtual ~IProjectRepository() = default;

    [[nodiscard]] virtual domain::engineering::ProjectMetadata createProject(
        const domain::engineering::ProjectDocument& doc) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::ProjectDocument> getProject(
        std::string_view projectId) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::ProjectMetadata> listProjects() const = 0;

    /// 保存工程模型（增量更新）
    /// baseRevision: 调用方期望的当前修订号，用于乐观锁冲突检测
    /// 返回新修订号；若 baseRevision 不匹配则抛出 std::runtime_error 包含 PROJECT_VERSION_CONFLICT
    [[nodiscard]] virtual int64_t saveProjectModel(
        std::string_view projectId,
        const domain::engineering::ProjectModel& model,
        int64_t baseRevision,
        std::string_view changedBy,
        std::string_view changeSummary) = 0;

    [[nodiscard]] virtual bool saveProjectDocument(
        const domain::engineering::ProjectDocument& doc) = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::ProjectRevision> getRevisions(
        std::string_view projectId) const = 0;

    virtual void saveValidationResult(
        std::string_view projectId,
        const domain::engineering::ModelValidationResult& result) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::ModelValidationResult> getValidationResult(
        std::string_view projectId) const = 0;

    [[nodiscard]] virtual domain::engineering::ProjectSnapshot generateSnapshot(
        std::string_view projectId) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::ProjectSnapshot> getSnapshot(
        std::string_view snapshotId) const = 0;

    [[nodiscard]] virtual bool archiveProject(std::string_view projectId) = 0;

    [[nodiscard]] virtual bool deleteProject(std::string_view projectId) = 0;
};

}  // namespace huayan::application::engineering
