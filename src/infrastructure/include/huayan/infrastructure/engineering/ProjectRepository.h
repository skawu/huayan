#pragma once

#include <huayan/application/engineering/IProjectRepository.h>

#include <filesystem>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace huayan::infrastructure::engineering {

/// 基于文件系统的工程数据存储实现
/// 每工程一个目录，包含 project.json、snapshots/、validation.json
/// #2684（TD-11 WBS-04）：写入采用唯一物理原子提交原语
/// （见 huayan/infrastructure/storage/PhysicalFileCommit.h）：唯一隔离 stage +
/// 完整写入/持久化屏障 + 同文件系统原子 replace + 提交后 durability 证据；
/// 禁止固定 `.tmp`、delete-then-rename 与就地 truncate 回退。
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

    /// #2684 R5/R6（Round-2 blocker 1/2）：ProjectDocument 写路径的稳定三态版本
    /// （candidate-before-commit；不把 PreCommitFailure 与 OutcomeUnknown 压成 bool）。
    [[nodiscard]] application::engineering::ProjectWriteOutcome
    saveProjectDocumentStable(
        const domain::engineering::ProjectDocument& doc) override;

    [[nodiscard]] application::engineering::ProjectWriteOutcome
    saveProjectModelStable(
        std::string_view projectId,
        const domain::engineering::ProjectModel& model,
        int64_t baseRevision,
        std::string_view changedBy,
        std::string_view changeSummary,
        int64_t& outNewRevision) override;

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

    /// #1222 F2：把 `doc.model`（compatibility mirror）经**本类唯一**的
    /// `encodeModelToContent` 编码进 canonical `content` envelope 后再序列化。
    ///
    /// 存在的理由：`serializeProject` 只输出 canonical `content`，不写
    /// `doc.model`；而 Designer 的 ordinary save 持有的是 `ProjectModel`。
    /// 若在 Designer 侧重造编码逻辑即构成 HR-02 禁止的「第二个 serializer」，
    /// 故由本类（encoding 的既有唯一所有者）提供这一个薄入口。
    /// 不新增 schema、不改 canonical 业务字段、不复制 M1~M6 编码。
    static std::string serializeProjectWithModel(
        const domain::engineering::ProjectDocument& doc);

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

    /// 更新内存索引中的工程，然后落盘（#2684 R6：物理提交成功后才更新内存）
    void updateAndFlush(const std::string& projectId,
                        domain::engineering::ProjectDocument doc);

    /// #2684 R6：稳定结果版本。仅当物理提交 committed 时更新权威内存态并返回 true；
    /// pre-commit 失败或结果未知返回 false 且不改变内存/既有文件（last-good）。
    bool updateAndFlushStable(const std::string& projectId,
                              domain::engineering::ProjectDocument doc);

    /// #2684 R5（Round-2 blocker 2）：三态稳定结果版本（不压成 bool）。
    [[nodiscard]] application::engineering::ProjectWriteOutcome
    updateAndFlushOutcome(const std::string& projectId,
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
