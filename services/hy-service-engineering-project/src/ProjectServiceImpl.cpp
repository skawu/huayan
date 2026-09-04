#include "ProjectServiceImpl.h"

#include <algorithm>
#include <chrono>
#include <random>
#include <sstream>

namespace huayan::service::engineeringproject {

namespace {

std::tm localTimeSafe(std::time_t t)
{
    std::tm result{};
#ifdef _WIN32
    ::localtime_s(&result, &t);
#else
    ::localtime_r(&t, &result);
#endif
    return result;
}

} // anonymous namespace

ProjectServiceImpl::ProjectServiceImpl(
    std::unique_ptr<application::engineering::IProjectRepository> repository)
    : m_repository(std::move(repository))
{
}

domain::engineering::ProjectMetadata ProjectServiceImpl::createProject(
    std::string_view name,
    std::string_view description,
    std::string_view createdBy)
{
    domain::engineering::ProjectDocument doc;
    doc.metadata.id.value = generateProjectId();
    doc.metadata.name = std::string(name);
    doc.metadata.description = std::string(description);
    doc.metadata.createdBy = std::string(createdBy);
    doc.metadata.status = domain::engineering::ProjectStatus::Draft;

    return m_repository->createProject(doc);
}

std::vector<domain::engineering::ProjectMetadata> ProjectServiceImpl::listProjects() const
{
    return m_repository->listProjects();
}

std::optional<domain::engineering::ProjectDocument> ProjectServiceImpl::getProject(
    std::string_view projectId) const
{
    return m_repository->getProject(projectId);
}

domain::engineering::ProjectMetadata ProjectServiceImpl::updateProjectModel(
    std::string_view projectId,
    const domain::engineering::ProjectModel& model,
    int64_t baseRevision,
    std::string_view changedBy,
    std::string_view changeSummary)
{
    const auto newRev = m_repository->saveProjectModel(
        projectId, model, baseRevision, changedBy, changeSummary);
    if (newRev < 0) {
        throw std::runtime_error("project not found: " + std::string(projectId));
    }

    const auto doc = m_repository->getProject(projectId);
    if (!doc.has_value()) {
        throw std::runtime_error("project not found after save: " + std::string(projectId));
    }
    return doc->metadata;
}

domain::engineering::ModelValidationResult ProjectServiceImpl::validateProject(
    std::string_view projectId) const
{
    const auto doc = m_repository->getProject(projectId);
    if (!doc.has_value()) {
        throw std::runtime_error("project not found: " + std::string(projectId));
    }

    auto result = runValidation(doc.value());
    m_repository->saveValidationResult(projectId, result);
    return result;
}

bool ProjectServiceImpl::addAssetReference(
    std::string_view projectId,
    std::string_view assetId,
    std::string_view assetVersion,
    std::string_view packageId)
{
    // #2659 C3 fail-closed（mutation 前）：既有 addAssetReference 输入形状是
    // legacy AssetReferenceItem（assetId/packageId 任意字符串），在 frozen
    // ADR-HY-015 / WBS-03 ReferenceSpec Authority 下无法无损映射：
    //   - ReferenceSpec.targetIdentity 必须是 CanonicalId（RFC 9562 UUIDv4），
    //     且无已授权的 legacy-任意资产 ID 兼容映射；
    //   - packageId 在 ReferenceSpec 中没有 frozen owner（dependencyRef 是依赖图
    //     引用键，语义不同）。
    // 因此不得"静默接受后落盘时丢弃"（silent accept→reload loss = 0 硬约束），
    // 在触碰任何持久化前抛可诊断 AUTHORITY_GAP。canonical 引用路径（调用方直接
    // 构造 ReferenceSpec 写入 doc.references）由 repository canonical reader/writer
    // 支持（WBS-03 root references）。
    (void)projectId; (void)assetId; (void)assetVersion; (void)packageId;
    throw std::runtime_error(
        "AUTHORITY_GAP: addAssetReference(legacy AssetReferenceItem input) cannot be "
        "losslessly represented under frozen canonical Authority — ReferenceSpec."
        "targetIdentity requires a CanonicalId and no compatibility mapping for legacy "
        "arbitrary asset/package IDs is authorized (#2659 C3); refer to WBS-03 root "
        "references via canonical ReferenceSpec instead.");
}

bool ProjectServiceImpl::removeAssetReference(
    std::string_view projectId,
    std::string_view assetId)
{
    // #2659 C3 fail-closed：与 addAssetReference 同因（legacy 任意 assetId 无可授权
    // 兼容映射）；remove 亦不得在无法 canonical 表达时假装成功。
    (void)projectId; (void)assetId;
    throw std::runtime_error(
        "AUTHORITY_GAP: removeAssetReference(legacy AssetReferenceItem input) cannot be "
        "losslessly represented under frozen canonical Authority (#2659 C3); no authorized "
        "compatibility mapping for legacy arbitrary asset IDs — manage references via "
        "canonical WBS-03 ReferenceSpec instead.");
}

domain::engineering::ProjectSnapshot ProjectServiceImpl::generateSnapshot(
    std::string_view projectId)
{
    const auto validation = validateProject(projectId);
    if (!domain::engineering::isValidationPassed(validation)) {
        throw std::runtime_error(
            "cannot generate snapshot: validation has blockers for project: "
            + std::string(projectId));
    }

    return m_repository->generateSnapshot(projectId);
}

std::optional<domain::engineering::ProjectSnapshot> ProjectServiceImpl::getSnapshot(
    std::string_view snapshotId) const
{
    return m_repository->getSnapshot(snapshotId);
}

domain::engineering::ProjectMetadata ProjectServiceImpl::archiveProject(
    std::string_view projectId)
{
    if (!m_repository->archiveProject(projectId)) {
        throw std::runtime_error("project not found: " + std::string(projectId));
    }
    const auto doc = m_repository->getProject(projectId);
    if (!doc.has_value()) {
        throw std::runtime_error("project data lost after archive: " + std::string(projectId));
    }
    return doc->metadata;
}

std::string ProjectServiceImpl::generateProjectId()
{
    const auto now = std::chrono::system_clock::now();
    const auto tt = std::chrono::system_clock::to_time_t(now);
    const auto tm = localTimeSafe(tt);

    std::ostringstream oss;
    oss << "proj_"
        << std::put_time(&tm, "%Y%m%d%H%M%S")
        << "_";

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    for (int i = 0; i < 8; ++i) {
        oss << std::hex << dis(gen);
    }

    return oss.str();
}

domain::engineering::ModelValidationResult ProjectServiceImpl::runValidation(
    const domain::engineering::ProjectDocument& doc) const
{
    domain::engineering::ModelValidationResult result;
    result.projectId = doc.metadata.id.value;
    result.revision = doc.revisionNumber;

    if (doc.metadata.name.empty()) {
        result.blockers.push_back({
            .severity = domain::engineering::ValidationSeverity::Blocker,
            .code = "E-001",
            .category = "structure",
            .message = "工程名称不能为空",
            .sourceId = doc.metadata.id.value,
            .suggestion = "请设置工程名称"
        });
    }

    if (doc.model.objects.empty()) {
        result.warnings.push_back({
            .severity = domain::engineering::ValidationSeverity::Warning,
            .code = "W-001",
            .category = "structure",
            .message = "工程模型中尚未添加任何对象",
            .sourceId = doc.metadata.id.value,
            .suggestion = "请添加至少一个对象到工程模型中"
        });
    }

    for (const auto& binding : doc.model.tagBindings) {
        if (binding.tagId.empty()) {
            result.errors.push_back({
                .severity = domain::engineering::ValidationSeverity::Error,
                .code = "E-002",
                .category = "reference",
                .message = "存在绑定到空 ID 的标签绑定",
                .sourceId = binding.objectId,
                .suggestion = "请检查标签绑定的目标 ID"
            });
        }
        if (binding.objectId.empty()) {
            result.errors.push_back({
                .severity = domain::engineering::ValidationSeverity::Error,
                .code = "E-003",
                .category = "reference",
                .message = "存在未绑定对象的标签绑定",
                .sourceId = binding.tagId,
                .suggestion = "请为标签绑定指定目标对象"
            });
        }
    }

    for (const auto& ref : doc.assetReferences) {
        if (ref.assetId.empty()) {
            result.errors.push_back({
                .severity = domain::engineering::ValidationSeverity::Error,
                .code = "E-004",
                .category = "reference",
                .message = "存在资产 ID 为空的引用",
                .sourceId = doc.metadata.id.value,
                .suggestion = "请移除无效的资产引用"
            });
        }
    }

    {
        std::ostringstream summary;
        summary << "校验完成："
                << result.blockers.size() << " 个阻断项，"
                << result.errors.size() << " 个错误，"
                << result.warnings.size() << " 个警告，"
                << result.suggestions.size() << " 个建议";
        result.summary = summary.str();
    }

    return result;
}

}  // namespace huayan::service::engineeringproject
