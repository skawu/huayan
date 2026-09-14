#include "runtimecanonicalload.h"

#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <sstream>
#include <utility>

namespace huayan::runtime {

namespace {

using infrastructure::engineering::ProjectRepository;
using ReadStatus = infrastructure::engineering::ProjectRepository::ProjectDocumentReadStatus;

constexpr const char* kCanonicalAuthority =
    "huayan::domain::engineering::ProjectDocument";

constexpr const char* kCanonicalLoadedToken = "canonical-project-loaded";
constexpr const char* kLegacyMigrationRequiredToken = "legacy-migration-required";
constexpr const char* kUnsupportedVersionToken = "unsupported-canonical-version";
constexpr const char* kInvalidCanonicalToken = "invalid-canonical-project";
constexpr const char* kValidationFailureToken = "canonical-validation-failure";
constexpr const char* kFileIoFailureToken = "project-file-io-failure";
constexpr const char* kNotCanonicalToken = "not-a-canonical-project";

/// 跨平台 UTF-8 路径文本（诊断/日志只需稳定可读）。
std::string utf8Path(const std::filesystem::path& path)
{
#if defined(__cpp_lib_char8_t)
    const std::u8string u8 = path.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
#else
    return path.u8string();
#endif
}

std::string pagesCountDetail(const domain::engineering::ProjectDocument& doc)
{
    return std::to_string(doc.model.pages.size());
}

}  // namespace

const char* runtimeProjectLoadStateToken(RuntimeProjectLoadState state) noexcept
{
    switch (state) {
    case RuntimeProjectLoadState::CanonicalLoaded:             return kCanonicalLoadedToken;
    case RuntimeProjectLoadState::LegacyMigrationRequired:     return kLegacyMigrationRequiredToken;
    case RuntimeProjectLoadState::UnsupportedCanonicalVersion: return kUnsupportedVersionToken;
    case RuntimeProjectLoadState::InvalidCanonicalProject:     return kInvalidCanonicalToken;
    case RuntimeProjectLoadState::CanonicalValidationFailure:  return kValidationFailureToken;
    case RuntimeProjectLoadState::FileIOFailure:               return kFileIoFailureToken;
    case RuntimeProjectLoadState::NotACanonicalProject:        return kNotCanonicalToken;
    }
    return kNotCanonicalToken;
}

const char* runtimeProjectLoadStateReadStatus(RuntimeProjectLoadState state) noexcept
{
    switch (state) {
    case RuntimeProjectLoadState::CanonicalLoaded:
        return ProjectRepository::projectDocumentReadStatusName(ReadStatus::Ok);
    case RuntimeProjectLoadState::LegacyMigrationRequired:
        return ProjectRepository::projectDocumentReadStatusName(ReadStatus::LegacyUnmigrated);
    case RuntimeProjectLoadState::UnsupportedCanonicalVersion:
        return ProjectRepository::projectDocumentReadStatusName(ReadStatus::UnsupportedVersion);
    case RuntimeProjectLoadState::InvalidCanonicalProject:
    case RuntimeProjectLoadState::CanonicalValidationFailure:
        return ProjectRepository::projectDocumentReadStatusName(ReadStatus::InvalidOrCorrupt);
    case RuntimeProjectLoadState::FileIOFailure:
        return ProjectRepository::projectDocumentReadStatusName(ReadStatus::FileUnavailable);
    case RuntimeProjectLoadState::NotACanonicalProject:
        return ProjectRepository::projectDocumentReadStatusName(ReadStatus::NotCanonical);
    }
    return ProjectRepository::projectDocumentReadStatusName(ReadStatus::NotCanonical);
}

const char* runtimeProjectPrimaryMessage(RuntimeProjectLoadState state) noexcept
{
    switch (state) {
    case RuntimeProjectLoadState::CanonicalLoaded:
        return "已加载 canonical 工程文档（Runtime 唯一工程真值）。";
    case RuntimeProjectLoadState::LegacyMigrationRequired:
        return "该工程尚未完成 canonical 迁移，Runtime 无法运行它；请先在工程迁移边界生成并提交 canonical 工程，再用 Runtime 打开。";
    case RuntimeProjectLoadState::UnsupportedCanonicalVersion:
        return "该 canonical 工程的版本不受当前 Runtime 支持；请升级 Runtime 或使用受支持的工程版本。";
    case RuntimeProjectLoadState::InvalidCanonicalProject:
        return "该工程文件已损坏或不符合 canonical 工程结构，Runtime 已停止加载。";
    case RuntimeProjectLoadState::CanonicalValidationFailure:
        return "该 canonical 工程存在阻断性校验问题；请修复后再由 Runtime 运行。";
    case RuntimeProjectLoadState::FileIOFailure:
        return "无法读取工程文件；请确认文件存在、可读且未被占用。";
    case RuntimeProjectLoadState::NotACanonicalProject:
        return "所选文件不是 Huayan canonical 工程文件；Runtime 只运行已经提交成功的 canonical 工程。";
    }
    return "工程加载失败。";
}

RuntimeProjectLoadResult
loadRuntimeProjectFromCanonicalPath(const std::filesystem::path& target)
{
    RuntimeProjectLoadResult result;
    result.sourcePath = utf8Path(target);

    const auto diagnosed = ProjectRepository::readDocumentFromPathDiagnosed(target);
    result.schemaVersion = diagnosed.schemaVersion;
    result.detail = diagnosed.detail;

    switch (diagnosed.status) {
    case ReadStatus::Ok:
        break;
    case ReadStatus::FileUnavailable:
        result.state = RuntimeProjectLoadState::FileIOFailure;
        return result;
    case ReadStatus::LegacyUnmigrated:
        result.state = RuntimeProjectLoadState::LegacyMigrationRequired;
        return result;
    case ReadStatus::UnsupportedVersion:
        result.state = RuntimeProjectLoadState::UnsupportedCanonicalVersion;
        return result;
    case ReadStatus::InvalidOrCorrupt:
        result.state = RuntimeProjectLoadState::InvalidCanonicalProject;
        return result;
    case ReadStatus::NotCanonical:
        result.state = RuntimeProjectLoadState::NotACanonicalProject;
        return result;
    }

    // canonical 文档已由唯一 codec 解码：只做 canonical 契约校验，绝不重解释内容。
    if (!domain::engineering::isValidProjectDocument(diagnosed.document)) {
        result.state = RuntimeProjectLoadState::InvalidCanonicalProject;
        result.detail = "canonical identity/name invariant failed (metadata.id/name)";
        return result;
    }
    if (diagnosed.document.validation.has_value()
        && !domain::engineering::isValidationPassed(*diagnosed.document.validation)) {
        result.state = RuntimeProjectLoadState::CanonicalValidationFailure;
        result.detail = "canonical validation envelope reports "
            + std::to_string(diagnosed.document.validation->blockers.size())
            + " blocker(s)";
        return result;
    }

    result.state = RuntimeProjectLoadState::CanonicalLoaded;
    result.document = diagnosed.document;
    result.authority = kCanonicalAuthority;
    result.detail = "pages=" + pagesCountDetail(result.document);
    return result;
}

std::vector<std::string> runtimeProjectLoadLogLines(const RuntimeProjectLoadResult& result)
{
    std::vector<std::string> lines;
    const std::string prefix = "[huayan-runtime] project-load ";
    lines.push_back(prefix + "state=" + runtimeProjectLoadStateToken(result.state));
    lines.push_back(prefix + "path=" + result.sourcePath);
    lines.push_back(prefix + "primary=" + runtimeProjectPrimaryMessage(result.state));
    if (!result.detail.empty()) {
        lines.push_back(prefix + "detail=" + result.detail);
    }
    if (!result.schemaVersion.empty()) {
        lines.push_back(prefix + "schemaVersion=" + result.schemaVersion);
    }
    if (result.ok()) {
        lines.push_back(prefix + "authority=" + result.authority);
        lines.push_back(prefix + "projectId=" + result.document.metadata.id.value
                        + " name=" + result.document.metadata.name);
        lines.push_back(prefix + "pages=" + pagesCountDetail(result.document));
    } else {
        // fail-closed 事实必须在日志中可机械核对（不进入 running）。
        lines.push_back(prefix + "failClosed=true");
    }
    return lines;
}

bool runtimeProjectLoadFailsClosed(RuntimeProjectLoadState state) noexcept
{
    return state != RuntimeProjectLoadState::CanonicalLoaded;
}

int runtimeProjectLoadExitCode(const RuntimeProjectLoadResult& result) noexcept
{
    if (result.ok()) {
        return 0;
    }
    // 稳定非 0：I/O/工程内容问题与「不是工程文件」区分，便于脚本与现场定位。
    switch (result.state) {
    case RuntimeProjectLoadState::CanonicalLoaded:
        return 0;
    case RuntimeProjectLoadState::FileIOFailure:
        return 2;
    case RuntimeProjectLoadState::LegacyMigrationRequired:
        return 3;
    case RuntimeProjectLoadState::UnsupportedCanonicalVersion:
        return 4;
    case RuntimeProjectLoadState::InvalidCanonicalProject:
    case RuntimeProjectLoadState::CanonicalValidationFailure:
        return 5;
    case RuntimeProjectLoadState::NotACanonicalProject:
        return 6;
    }
    return 1;
}

}  // namespace huayan::runtime
