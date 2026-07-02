#include "ProjectServiceImpl.h"

#include <algorithm>
#include <chrono>
#include <random>
#include <sstream>

namespace huayan::service::engineeringproject {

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
    std::string_view changedBy,
    std::string_view changeSummary)
{
    const auto newRev = m_repository->saveProjectModel(projectId, model, changedBy, changeSummary);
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
    auto doc = m_repository->getProject(projectId);
    if (!doc.has_value()) {
        return false;
    }

    // 检查是否已存在相同引用
    const auto& refs = doc->assetReferences;
    const auto it = std::find_if(refs.begin(), refs.end(),
        [&](const domain::engineering::AssetReferenceItem& item) {
            return item.assetId == assetId;
        });
    if (it != refs.end()) {
        return true;  // 已存在，视为成功
    }

    domain::engineering::AssetReferenceItem ref;
    ref.assetId = std::string(assetId);
    ref.assetVersion = std::string(assetVersion);
    ref.packageId = std::string(packageId);
    doc->assetReferences.push_back(std::move(ref));

    return m_repository->saveProjectDocument(doc.value());
}

bool ProjectServiceImpl::removeAssetReference(
    std::string_view projectId,
    std::string_view assetId)
{
    auto doc = m_repository->getProject(projectId);
    if (!doc.has_value()) {
        return false;
    }

    auto& refs = doc->assetReferences;
    const auto it = std::remove_if(refs.begin(), refs.end(),
        [&](const domain::engineering::AssetReferenceItem& item) {
            return item.assetId == assetId;
        });
    if (it == refs.end()) {
        return true;  // 不存在，视为成功
    }

    refs.erase(it, refs.end());
    return m_repository->saveProjectDocument(doc.value());
}

domain::engineering::ProjectSnapshot ProjectServiceImpl::generateSnapshot(
    std::string_view projectId)
{
    // 生成快照前先校验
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
    std::tm tm{};
    ::localtime_s(&tm, &tt);

    std::ostringstream oss;
    oss << "proj_"
        << std::put_time(&tm, "%Y%m%d%H%M%S")
        << "_";

    // 添加随机后缀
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

    // V1.0 基础校验规则

    // 1. 工程基本信息校验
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

    // 2. 模型完整性校验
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

    // 3. 标签绑定校验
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

    // 4. 资产引用校验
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

    // 生成摘要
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
