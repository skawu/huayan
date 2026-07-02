#pragma once

#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectMetadata.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

class IProjectService {
public:
    virtual ~IProjectService() = default;

    [[nodiscard]] virtual domain::engineering::ProjectMetadata createProject(
        std::string_view name,
        std::string_view description,
        std::string_view createdBy) = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::ProjectMetadata> listProjects() const = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::ProjectDocument> getProject(
        std::string_view projectId) const = 0;

    /// 更新工程模型。baseRevision 是乐观锁校验依据。
    [[nodiscard]] virtual domain::engineering::ProjectMetadata updateProjectModel(
        std::string_view projectId,
        const domain::engineering::ProjectModel& model,
        int64_t baseRevision,
        std::string_view changedBy,
        std::string_view changeSummary) = 0;

    [[nodiscard]] virtual domain::engineering::ModelValidationResult validateProject(
        std::string_view projectId) const = 0;

    [[nodiscard]] virtual bool addAssetReference(
        std::string_view projectId,
        std::string_view assetId,
        std::string_view assetVersion,
        std::string_view packageId) = 0;

    [[nodiscard]] virtual bool removeAssetReference(
        std::string_view projectId,
        std::string_view assetId) = 0;

    [[nodiscard]] virtual domain::engineering::ProjectSnapshot generateSnapshot(
        std::string_view projectId) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::ProjectSnapshot> getSnapshot(
        std::string_view snapshotId) const = 0;

    [[nodiscard]] virtual domain::engineering::ProjectMetadata archiveProject(
        std::string_view projectId) = 0;
};

}  // namespace huayan::application::engineering
