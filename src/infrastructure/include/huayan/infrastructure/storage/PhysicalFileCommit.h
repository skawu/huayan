#pragma once

// #2684（TD-11 WBS-04）：canonical ProjectDocument 文件持久化的**唯一物理原子提交
// 原语**（infrastructure-local）。
//
// 依据：Issue #2684 R1-R5 / #1391 comment 5303587374（TD-03↔TD-11 interface）。
// TD-03 WBS-04 拥有 logical atomicity（何时 flush/何时成为权威内存态）；本原语只提供
// 物理提交，**不**进入 ProjectDocument root、不改 schema、不改 canonical 业务字段。
//
// 契约要点：
//   * 唯一隔离 stage：同目录、同文件系统、每次尝试唯一名，绝不被观察为权威 target；
//   * 完整写入 + stage 持久化屏障：短写检测 + flush + 平台 durable-file barrier；
//   * 原子替换提交点：同文件系统原子 publish/replace；
//     **禁止** delete-then-rename / 覆盖复制 / 失败后对 final WriteOnly|Truncate；
//   * 提交后 durability 证据：无法证明则返回 OutcomeUnknown/RecoveryRequired，
//     绝不报普通成功、绝不盲目当新 revision 重试；
//   * 已知 pre-commit 失败：target 字节不变（保留 last-good）+ best-effort 清理 stage。

#include <filesystem>
#include <string>

namespace huayan::infrastructure::storage {

/// #2684（Round-2 blocker 4）：infrastructure-local test-only fault-injection。
/// 仅用于 deterministic 回归证明（stage write / stage durability / replace /
/// post-commit confirmation ambiguity）；不暴露任何产品 API、不影响生产默认行为
/// （默认 mask=0）。
enum class PhysicalCommitFault : unsigned {
    None = 0,
    StageWrite = 1u << 0,
    StageDurability = 1u << 1,
    Replace = 1u << 2,
    PostCommitConfirmation = 1u << 3,
};

/// 设置/清除 fault mask（仅测试使用；返回旧值）。
unsigned setPhysicalCommitFaultMask(unsigned mask) noexcept;

/// 物理提交结果（stable machine outcome；无部分成功）。
enum class PhysicalCommitStatus {
    Committed,                 ///< target 已原子发布且 durable
    PreCommitFailure,          ///< 已知 pre-commit 失败；target 字节不变（last-good 保留）
    OutcomeUnknownRecoveryRequired,  ///< 提交点后无法确证；不得报成功、不得盲目重试
};

struct PhysicalCommitResult {
    PhysicalCommitStatus status{PhysicalCommitStatus::PreCommitFailure};
    std::string stagePath;    ///< 本次尝试的隔离 stage 路径（诊断用）
    std::string detail;       ///< 稳定技术诊断（平台 errno/原因类别）

    [[nodiscard]] bool committed() const noexcept
    {
        return status == PhysicalCommitStatus::Committed;
    }
};

/// 将 `content` 物理原子地提交到 `target`（创建或替换）。
///
/// 不抛异常：所有失败以稳定 status + 技术 detail 表达（fail-closed）。
/// 并发调用对同一 target 不共享 stage（每次尝试唯一身份）。
[[nodiscard]] PhysicalCommitResult commitFileAtomically(
    const std::filesystem::path& target, const std::string& content);

/// 仅创建新目标：复用相同 stage、屏障与三态契约，但提交点原子拒绝任何
/// 已有目标（文件、目录、符号链接等）。并发同目标至多一个成功。
/// 新副本仅创建者读写：POSIX 0600 并要求目标父目录由创建者拥有、非组/其他
/// 用户可写；Windows 显式受保护的创建者 DACL。先证明实际权限，再写入；
/// 持有唯一 fd/HANDLE 完成写入/屏障/发布，不按路径重开。不能证明安全时拒绝，
/// 不使用 exists-then-replace，不回退继承宽权限，不改变普通保存。
/// 发布调用返回错误但不能证明未提交时，保留可能的目标及私有 stage，返回
/// OutcomeUnknownRecoveryRequired；只有已证明未提交的冲突才允许普通失败。
[[nodiscard]] PhysicalCommitResult commitNewFileAtomically(
    const std::filesystem::path& target, const std::string& content);

}  // namespace huayan::infrastructure::storage
