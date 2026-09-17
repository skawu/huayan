#pragma once

// #983：Runtime 工程加载的**唯一**入口（canonical-only）。
//
// 冻结目标（Issue #983 / comment 5658667939 §HR-02）：
//   1. `--project` 只读取**已经提交成功的 canonical** `huayan::domain::engineering::
//      ProjectDocument`，且只经批准的 canonical read seam
//      （`ProjectRepository::readDocumentFromPath*`）；
//   2. canonical document 是 Runtime 唯一工程 Authority；下游 Qt/model/QVariant
//      表示只是**派生视图**（见 runtimeprojectview.h），绝不是第二持久化根；
//   3. Runtime 生产链路不再有 `ProjectFileReader::readProject()` / 历史 Qt
//      ProjectModel 的 Authority fallback；
//   4. legacy/未迁移输入只报告 migration-required 并 fail-closed：Runtime **不**调用
//      #960 converter、不构造 IdentityMap、不写/覆盖 canonical 文件；
//   5. 不把 `huayan::domain::project::ProjectDocument` 提升为 engineering canonical root。
//
// 本模块刻意 **不解析任何 JSON**：canonical/legacy 形状与失败分类由 canonical codec 的
// 唯一所有者（`ProjectRepository::readDocumentFromPathDiagnosed`）给出，Runtime 只做
// 「分类 → 用户可见状态」的确定性映射（避免 Runtime-side parser duplication）。

#include <huayan/domain/engineering/ProjectDocument.h>

#include <filesystem>
#include <string>
#include <vector>

namespace huayan::runtime {

/// Runtime 工程加载的确定性状态（HR-06 六态 + 非工程文件）。
enum class RuntimeProjectLoadState {
    CanonicalLoaded,             ///< canonical ProjectDocument 加载成功（唯一成功态）
    LegacyMigrationRequired,     ///< legacy/未迁移输入：需先完成工程迁移
    UnsupportedCanonicalVersion, ///< canonical-shaped，但 schemaVersion 不受支持
    InvalidCanonicalProject,     ///< canonical-shaped 但损坏/缺 envelope/类型错误
    CanonicalValidationFailure,  ///< canonical 校验/引用失败（阻断项存在）
    FileIOFailure,               ///< 文件不存在/不可读/空
    NotACanonicalProject,        ///< 既非 canonical 也不是受支持的 legacy 工程
};

/// 稳定状态 token（日志、证据、UX 与测试锚点）。
[[nodiscard]] const char* runtimeProjectLoadStateToken(RuntimeProjectLoadState state) noexcept;

/// 稳定分类名（与 canonical codec 分类名对齐，证据可交叉核对）。
[[nodiscard]] const char* runtimeProjectLoadStateReadStatus(RuntimeProjectLoadState state) noexcept;

/// 面向用户的**主**说明：先讲影响与动作，不暴露 IdentityMap / 内部 token（HR-06）。
[[nodiscard]] const char* runtimeProjectPrimaryMessage(RuntimeProjectLoadState state) noexcept;

/// 加载结果。`document` 仅在 `ok()` 为真时有效。
struct RuntimeProjectLoadResult {
    RuntimeProjectLoadState state{RuntimeProjectLoadState::FileIOFailure};
    domain::engineering::ProjectDocument document;
    std::string sourcePath;      ///< 输入路径（UTF-8，诊断用）
    std::string schemaVersion;   ///< 可识别时的版本（诊断用，可空）
    std::string detail;          ///< 稳定技术详情（字段路径/原因；可空）
    std::string authority;       ///< 成功时为 canonical Authority 标识

    [[nodiscard]] bool ok() const noexcept
    {
        return state == RuntimeProjectLoadState::CanonicalLoaded;
    }
};

/// 唯一 canonical 加载入口：读**指定路径**的 committed canonical 工程。
/// 不抛异常；所有失败以确定性状态 + 技术详情表达（fail-closed）。
[[nodiscard]] RuntimeProjectLoadResult
loadRuntimeProjectFromCanonicalPath(const std::filesystem::path& target);

/// main.cpp/CLI 实际打印的启动日志行（测试直接断言同一函数，避免文案漂移）。
[[nodiscard]] std::vector<std::string>
runtimeProjectLoadLogLines(const RuntimeProjectLoadResult& result);

/// 失败态是否必须 fail-closed（禁止进入 running/预览，CLI 必须非 0 退出）。
[[nodiscard]] bool runtimeProjectLoadFailsClosed(RuntimeProjectLoadState state) noexcept;

/// CLI fail-closed 退出码（成功态为 0）。
[[nodiscard]] int runtimeProjectLoadExitCode(const RuntimeProjectLoadResult& result) noexcept;

}  // namespace huayan::runtime
