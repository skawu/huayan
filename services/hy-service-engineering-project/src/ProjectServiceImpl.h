#pragma once

#include <huayan/application/engineering/IProjectService.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <memory>
#include <string_view>

namespace huayan::service::engineeringproject {

/// hy-service-engineering-project 核心业务逻辑实现
class ProjectServiceImpl final : public application::engineering::IProjectService {
public:
    explicit ProjectServiceImpl(
        std::unique_ptr<application::engineering::IProjectRepository> repository);

    ~ProjectServiceImpl() override = default;

    // 禁止拷贝
    ProjectServiceImpl(const ProjectServiceImpl&) = delete;
    ProjectServiceImpl& operator=(const ProjectServiceImpl&) = delete;

    // ── IProjectService ────────────────────────────────────

    domain::engineering::ProjectMetadata createProject(
        std::string_view name,
        std::string_view description,
        std::string_view createdBy) override;

    std::vector<domain::engineering::ProjectMetadata> listProjects() const override;

    std::optional<domain::engineering::ProjectDocument> getProject(
        std::string_view projectId) const override;

    domain::engineering::ProjectMetadata updateProjectModel(
        std::string_view projectId,
        const domain::engineering::ProjectModel& model,
        std::string_view changedBy,
        std::string_view changeSummary) override;

    domain::engineering::ModelValidationResult validateProject(
        std::string_view projectId) const override;

    bool addAssetReference(
        std::string_view projectId,
        std::string_view assetId,
        std::string_view assetVersion,
        std::string_view packageId) override;

    bool removeAssetReference(
        std::string_view projectId,
        std::string_view assetId) override;

    domain::engineering::ProjectSnapshot generateSnapshot(
        std::string_view projectId) override;

    std::optional<domain::engineering::ProjectSnapshot> getSnapshot(
        std::string_view snapshotId) const override;

    domain::engineering::ProjectMetadata archiveProject(
        std::string_view projectId) override;

private:
    std::unique_ptr<application::engineering::IProjectRepository> m_repository;

    /// 生成项目 ID
    static std::string generateProjectId();

    /// 执行模型校验
    domain::engineering::ModelValidationResult runValidation(
        const domain::engineering::ProjectDocument& doc) const;
};

}  // namespace huayan::service::engineeringproject
