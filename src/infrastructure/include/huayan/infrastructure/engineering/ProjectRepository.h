#pragma once

#include <huayan/application/engineering/IProjectRepository.h>

#include <filesystem>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace huayan::infrastructure::engineering {

/// 基于文件系统的工程数据存储实现
/// 每工程一个目录，包含 project.json、snapshots/、validation.json
/// 写入采用原子策略：先写 .tmp，再 rename
class ProjectRepository final : public application::engineering::IProjectRepository {
public:
    explicit ProjectRepository(std::filesystem::path storageRoot);
    ~ProjectRepository() override = default;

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
        int64_t baseRevision,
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

    // ── JSON 序列化公开方法（canonical ProjectDocument 1.0.0 公共读写契约）──
    static std::string escapeJson(const std::string& s);
    static std::string unescapeJson(const std::string& s, size_t& pos);

    // canonical ProjectDocument 1.0.0 reader/writer（#2199 机器契约公共 API）
    static std::string serializeProject(const domain::engineering::ProjectDocument& doc);
    static domain::engineering::ProjectDocument deserializeProject(const std::string& json);

private:
    std::filesystem::path m_storageRoot;
    mutable std::mutex m_mutex;

    // 内存索引（运行期加速），事实持久化来源是磁盘文件
    mutable std::unordered_map<std::string, domain::engineering::ProjectDocument> m_projects;
    mutable std::unordered_map<std::string, domain::engineering::ModelValidationResult> m_validations;
    mutable std::unordered_map<std::string, domain::engineering::ProjectSnapshot> m_snapshots;

    // ── 文件路径 ──────────────────────────────────────────
    std::filesystem::path projectDir(std::string_view projectId) const;
    std::filesystem::path projectJsonPath(std::string_view projectId) const;
    std::filesystem::path validationJsonPath(std::string_view projectId) const;
    std::filesystem::path snapshotsDir(std::string_view projectId) const;
    std::filesystem::path snapshotJsonPath(std::string_view projectId, std::string_view snapshotId) const;

    // ── 持久化 ────────────────────────────────────────────
    /// 从磁盘加载所有工程
    void loadFromDisk();

    /// 将 ProjectDocument 写入磁盘（原子写入）
    void flushProject(const domain::engineering::ProjectDocument& doc);

    /// 更新内存索引中的工程，然后落盘
    void updateAndFlush(const std::string& projectId,
                        domain::engineering::ProjectDocument doc);

    // ── JSON 序列化（仅覆盖当前服务所需字段）──────────────
    static std::string serializeValidation(const domain::engineering::ModelValidationResult& r);
    static domain::engineering::ModelValidationResult deserializeValidation(const std::string& json);
    static std::string serializeSnapshot(const domain::engineering::ProjectSnapshot& s);
    static domain::engineering::ProjectSnapshot deserializeSnapshot(const std::string& json);

    // ── 工具 ──────────────────────────────────────────────
    std::string makeSnapshotId() const;
    static int64_t nowSec();

    /// 跨平台 localtime
    static std::tm localTimeSafe(std::time_t t);
};

}  // namespace huayan::infrastructure::engineering
