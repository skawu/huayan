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

    /// #1222 F2 / D2：把 `doc.model`（compatibility mirror）经**本类唯一**的
    /// `encodeModelToContent` 编码进 canonical `content` envelope 后再序列化。
    ///
    /// 存在的理由：`serializeProject` 只输出 canonical `content`，不写
    /// `doc.model`；而 Designer 的 ordinary save 持有的是 `ProjectModel`。
    /// 若在 Designer 侧重造编码逻辑即构成 HR-02 禁止的「第二个 serializer」，
    /// 故由本类（encoding 的既有唯一所有者）提供这一个薄入口。
    /// 不新增 schema、不改 canonical 业务字段、不复制 M1~M6 编码。
    static std::string serializeProjectWithModel(
        const domain::engineering::ProjectDocument& doc);

    // ── #1222 F2 / D2：path-targeted canonical production seam（exactly one）──
    //
    //  Designer 的 ordinary Save/Open 语义是「用户选定 filePath」，不能改为
    //  service-managed storageRoot store；同时 physical commit 与 canonical
    //  (de)serialize 的唯一所有者必须仍是本类（不得出现第二个 persistence
    //  orchestration owner）。因此本类提供**唯一**一对 path-targeted seam：
    //
    //    * 复用本类唯一 serializer/deserializer（含 canonical content→model 解码）
    //    * 复用 #2684 唯一物理提交原语
    //    * 不改变 `IProjectRepository` 的 projectId / service-store contract
    //      （path 语义属 concrete infrastructure adapter 职责，不下沉 application）
    //
    //  返回值是本类固定的三态 + 已解码文档，供调用方直接消费，避免调用方
    //  自行编排「serialize + commit + decode」。

    /// 把 canonical 文档原子提交到**指定路径**。
    ///
    /// static：该 seam 是 pure path-targeted 操作，不使用实例 storageRoot
    /// （Designer ordinary Save 的目标是用户选定 filePath，非 service store）。
    ///
    /// #1222 Round-3 blocker 1（canonical Authority）：本入口的契约是
    /// **通用 canonical-document 提交** —— `doc.content` 即持久化真值，
    /// **绝不**由派生 `doc.model` 重新生成 `content`（否则有效 #960 canonical
    /// content 会被兼容镜像覆盖）。需要「以 ProjectModel 为权威」的调用方必须
    /// 走 `commitProjectModelToPath()`。
    [[nodiscard]] static application::engineering::ProjectWriteOutcome
    commitDocumentToPath(const domain::engineering::ProjectDocument& doc,
                         const std::filesystem::path& target);

    /// 以**权威 `ProjectModel`** 提交到指定路径。
    ///
    /// #1222 Round-3 blocker 1：仅当调用方的显式契约是「权威 ProjectModel 更新」
    /// 时才使用本入口 —— 它会经本类唯一 `encodeModelToContent()` 把 model 编码为
    /// canonical `content`（model 即真值）。禁止对通用 canonical-document 提交
    /// 使用本入口。
    [[nodiscard]] static application::engineering::ProjectWriteOutcome
    commitProjectModelToPath(const domain::engineering::ProjectDocument& doc,
                             const std::filesystem::path& target);

    /// 从**指定路径**读取 canonical 文档；non-canonical / 不可解析返回 nullopt。
    /// 成功时返回的文档其 `model` 已由本类唯一解码路径还原（调用方无需再解码）。
    [[nodiscard]] static std::optional<domain::engineering::ProjectDocument>
    readDocumentFromPath(const std::filesystem::path& target);

    // ── #983：canonical 读取的**确定性失败分类**（同一解码路径，唯一 codec 所有者）──
    //
    // 存在的理由（#983 冻结目标 1/4 + HR-06）：Runtime 必须把「legacy/unmigrated」、
    // 「unsupported canonical version」、「invalid/corrupt」、「I/O 失败」分别投影为
    // **确定**的用户可见状态；但 Runtime **不得**自行解析 canonical/legacy JSON
    // （那会形成第二份 decoder/parser）。故分类由本类——canonical (de)serialize 与
    // legacy 形状知识的唯一所有者——在同一条解码路径上给出，调用方只做状态映射。
    //
    // 分类判据与 Designer ordinary open 的既有契约一致（同一冻结语义）：
    //   * canonical-shaped ⇔ 根对象出现 `metadata` / `revision` / `content` 任一；
    //   * canonical-shaped 且 schemaVersion == "1.0.0" 但无法解码 ⇒ InvalidOrCorrupt；
    //   * canonical-shaped 且 schemaVersion != "1.0.0"          ⇒ UnsupportedVersion；
    //   * 非 canonical-shaped 但匹配 legacy 形状（bare / 历史 Qt wrapper）⇒ LegacyUnmigrated；
    //   * 其余 ⇒ NotCanonical。
    // 绝不回退重解释：canonical-shaped 的输入**永不**被当作 legacy 接受。
    enum class ProjectDocumentReadStatus {
        Ok,                  ///< canonical 1.0.0 文档解码成功
        FileUnavailable,     ///< 不存在 / 无法打开 / 空文件（I/O 事实）
        NotCanonical,        ///< 既非 canonical-shaped，也不匹配受支持的 legacy 形状
        LegacyUnmigrated,    ///< 受支持的 legacy 形状（需先完成工程迁移）
        UnsupportedVersion,  ///< canonical-shaped，但 schemaVersion 非 "1.0.0"
        InvalidOrCorrupt,    ///< canonical-shaped 却缺 envelope / 类型错误 / 不可解码
    };

    struct ProjectDocumentReadResult {
        ProjectDocumentReadStatus status{ProjectDocumentReadStatus::InvalidOrCorrupt};
        domain::engineering::ProjectDocument document;   ///< 仅 status==Ok 时有效
        std::string schemaVersion;                       ///< 可识别时记录（诊断用，可空）
        std::string detail;                              ///< 稳定技术详情（可空）

        [[nodiscard]] bool ok() const noexcept
        {
            return status == ProjectDocumentReadStatus::Ok;
        }
    };

    /// 带确定性失败分类的 canonical 读取入口（与 `readDocumentFromPath` 同一解码路径）。
    [[nodiscard]] static ProjectDocumentReadResult
    readDocumentFromPathDiagnosed(const std::filesystem::path& target);

    struct ProjectDocumentCopyResult {
        application::engineering::ProjectWriteOutcome outcome{
            application::engineering::ProjectWriteOutcome::PreCommitFailure};
        ProjectDocumentReadStatus sourceStatus{ProjectDocumentReadStatus::FileUnavailable};
        std::string detail;

        [[nodiscard]] bool committed() const noexcept
        {
            return outcome == application::engineering::ProjectWriteOutcome::Committed;
        }
    };

    /// 已保存工程备份/从备份独立恢复：读取一次 source 并经唯一 canonical
    /// reader 验证后，把同一份原始字节提交至全新 target。保留身份、修订、
    /// 扩展及未知字段；不改动源工程、不写入活动会话、不等同另存为。
    /// 目标存在（含符号链接）或源损坏时 fail closed，不覆盖或重编码。
    /// 新独立副本以仅创建者读写为默认，不继承源或父目录的宽权限；
    /// 目标文件系统无法保证该策略时拒绝，源文件自身权限不变。
    [[nodiscard]] static ProjectDocumentCopyResult copySavedDocumentToNewPath(
        const std::filesystem::path& source, const std::filesystem::path& target);

    /// 稳定分类名（诊断、日志、证据与测试锚点使用）。
    [[nodiscard]] static const char* projectDocumentReadStatusName(
        ProjectDocumentReadStatus status) noexcept;

private:
    // The public reader and backup/copy use the same validation path.
    // validatedBytes is populated only on a successful canonical read.
    [[nodiscard]] static ProjectDocumentReadResult readDocumentFromPathDiagnosedImpl(
        const std::filesystem::path& source, std::string* validatedBytes);

    /// #1222 Round-3 blocker 1：两个 path-targeted 入口的共享实现。
    /// `authority` 决定 canonical `content` 与派生 `ProjectModel` 谁是持久化真值。
    [[nodiscard]] static application::engineering::ProjectWriteOutcome
    commitDocumentToPathImpl(
        const domain::engineering::ProjectDocument& doc,
        const std::filesystem::path& target,
        int authority);   // PathCommitAuthority（.cpp 内部枚举，避免头依赖）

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
