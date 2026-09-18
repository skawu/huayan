#pragma once

#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

/// #2684 R5（Round-2 blocker 2）：ProjectDocument 写路径的稳定提交结果。
///
/// 三态语义**不得**在 repository/application 边界被压成 bool 或普通 failure ——
/// 调用方必须能区分"确定未提交"与"提交点可能已越过、必须 RecoveryRequired"，
/// 从而满足"OutcomeUnknown 不得按 ordinary failure 盲目重试"。
/// 不暴露任何平台细节；不改变 ProjectDocument schema/字段。
enum class ProjectWriteOutcome {
    Committed,                      ///< 物理提交成功且已更新权威内存态
    PreCommitFailure,              ///< 确定未提交；last-good（文件+内存）不变，可安全重试
    OutcomeUnknownRecoveryRequired,///< 提交点可能已越过；不得按普通失败重试，需恢复流程
};

/// #2684 R5（Round-3 blocker 2）：**typed recovery-required error**。
///
/// 当写路径只能以异常/错误码退出（如 `createProject()` 无稳定返回通道，或 legacy
/// bool/int64 façade）时，`OutcomeUnknownRecoveryRequired` 绝不得被降级为普通
/// failure（`std::runtime_error`/`false`/`-1`/not-found）；必须以本类型向上传播，
/// 使调用方能区分"确定未提交（可安全重试）"与"提交点可能已越过（须恢复流程）"。
struct ProjectRecoveryRequiredError : std::runtime_error {
    explicit ProjectRecoveryRequiredError(std::string_view detail)
        : std::runtime_error("PROJECT_COMMIT_OUTCOME_UNKNOWN_RECOVERY_REQUIRED: "
                             + std::string(detail)) {}
};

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

    /// #2684 R5：稳定三态版本（ProjectDocument 写路径）。
    /// 保留原 bool 版本用于既有调用方；新调用方应消费三态以正确处置 OutcomeUnknown。
    [[nodiscard]] virtual ProjectWriteOutcome saveProjectDocumentStable(
        const domain::engineering::ProjectDocument& doc) = 0;

    /// #2684 R5：模型写路径的稳定三态版本（candidate-before-commit）。
    /// 返回 Committed 时 outNewRevision 为新修订号；另两态 last-good 保留。
    [[nodiscard]] virtual ProjectWriteOutcome saveProjectModelStable(
        std::string_view projectId,
        const domain::engineering::ProjectModel& model,
        int64_t baseRevision,
        std::string_view changedBy,
        std::string_view changeSummary,
        int64_t& outNewRevision) = 0;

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
