#pragma once

#include <huayan/application/engineering/IProjectRepository.h>

#include <filesystem>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace huayan::infrastructure::engineering {

/// 基于文件系统的工程数据存储实现
/// V1.0 使用本地文件存储，每工程一个文件
/// 后续版本可替换为数据库或对象存储
class ProjectRepository final : public application::engineering::IProjectRepository {
public:
    explicit ProjectRepository(std::filesystem::path storageRoot);
    ~ProjectRepository() override = default;

    // 禁止拷贝
    ProjectRepository(const ProjectRepository&) = delete;
    ProjectRepository& operator=(const ProjectRepository&) = delete;

    // ── IProjectRepository ────────────────────────────────

    domain::engineering::ProjectMetadata createProject(
        const domain::engineering::ProjectDocument& doc) override;

    std::optional<domain::engineering::ProjectDocument> getProject(
        std::string_view projectId) const override;

    std::vector<domain::engineering::ProjectMetadata> listProjects() const override;

    int64_t saveProjectModel(
        std::string_view projectId,
        const domain::engineering::ProjectModel& model,
        std::string_view changedBy,
        std::string_view changeSummary) override;

    bool saveProjectDocument(
        const domain::engineering::ProjectDocument& doc) override;

    std::vector<domain::engineering::ProjectRevision> getRevisions(
        std::string_view projectId) const override;

    void saveValidationResult(
        std::string_view projectId,
        const domain::engineering::ModelValidationResult& result) override;

    std::optional<domain::engineering::ModelValidationResult> getValidationResult(
        std::string_view projectId) const override;

    domain::engineering::ProjectSnapshot generateSnapshot(
        std::string_view projectId) override;

    std::optional<domain::engineering::ProjectSnapshot> getSnapshot(
        std::string_view snapshotId) const override;

    bool archiveProject(std::string_view projectId) override;

    bool deleteProject(std::string_view projectId) override;

private:
    std::filesystem::path m_storageRoot;
    mutable std::mutex m_mutex;

    // 内存缓存（V1.0 简易实现）
    mutable std::unordered_map<std::string, domain::engineering::ProjectDocument> m_projects;
    mutable std::unordered_map<std::string, domain::engineering::ModelValidationResult> m_validations;
    mutable std::unordered_map<std::string, domain::engineering::ProjectSnapshot> m_snapshots;
    int64_t m_nextRevision{1};

    std::string makeProjectPath(std::string_view projectId) const;
    std::string makeSnapshotId() const;
    static int64_t nowSec();
};

}  // namespace huayan::infrastructure::engineering
