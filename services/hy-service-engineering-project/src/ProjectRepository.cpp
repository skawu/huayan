#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>

namespace huayan::infrastructure::engineering {

ProjectRepository::ProjectRepository(std::filesystem::path storageRoot)
    : m_storageRoot(std::move(storageRoot))
{
    std::filesystem::create_directories(m_storageRoot);
}

domain::engineering::ProjectMetadata ProjectRepository::createProject(
    const domain::engineering::ProjectDocument& doc)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    domain::engineering::ProjectDocument stored = doc;
    const auto now = nowSec();

    stored.metadata.createdAt = now;
    stored.metadata.updatedAt = now;
    stored.metadata.status = domain::engineering::ProjectStatus::Draft;
    stored.revisionNumber = 0;

    // 初始修订
    domain::engineering::ProjectRevision initialRev;
    initialRev.revision = 0;
    initialRev.createdBy = stored.metadata.createdBy;
    initialRev.createdAt = now;
    initialRev.changeSummary = "工程创建";
    initialRev.preChangeRevision = -1;
    stored.revisions.push_back(std::move(initialRev));

    const auto id = stored.metadata.id.value;
    m_projects[id] = std::move(stored);

    return m_projects[id].metadata;
}

std::optional<domain::engineering::ProjectDocument> ProjectRepository::getProject(
    std::string_view projectId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_projects.find(std::string(projectId));
    if (it == m_projects.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<domain::engineering::ProjectMetadata> ProjectRepository::listProjects() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::engineering::ProjectMetadata> result;
    result.reserve(m_projects.size());
    for (const auto& [_, doc] : m_projects) {
        result.push_back(doc.metadata);
    }
    return result;
}

int64_t ProjectRepository::saveProjectModel(
    std::string_view projectId,
    const domain::engineering::ProjectModel& model,
    std::string_view changedBy,
    std::string_view changeSummary)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto key = std::string(projectId);
    auto it = m_projects.find(key);
    if (it == m_projects.end()) {
        return -1;
    }

    auto& doc = it->second;
    const auto now = nowSec();
    const int64_t newRev = m_nextRevision++;

    // 更新模型
    doc.model = model;
    doc.revisionNumber = newRev;
    doc.metadata.updatedAt = now;
    doc.metadata.updatedBy = std::string(changedBy);
    doc.metadata.status = domain::engineering::ProjectStatus::Active;

    // 追加修订记录
    domain::engineering::ProjectRevision rev;
    rev.revision = newRev;
    rev.createdBy = std::string(changedBy);
    rev.createdAt = now;
    rev.changeSummary = std::string(changeSummary);
    rev.preChangeRevision = newRev > 0 ? newRev - 1 : -1;
    doc.revisions.push_back(std::move(rev));

    return newRev;
}

bool ProjectRepository::saveProjectDocument(const domain::engineering::ProjectDocument& doc)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_projects[doc.metadata.id.value] = doc;
    return true;
}

std::vector<domain::engineering::ProjectRevision> ProjectRepository::getRevisions(
    std::string_view projectId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_projects.find(std::string(projectId));
    if (it == m_projects.end()) {
        return {};
    }
    return it->second.revisions;
}

void ProjectRepository::saveValidationResult(
    std::string_view projectId,
    const domain::engineering::ModelValidationResult& result)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_validations[std::string(projectId)] = result;
}

std::optional<domain::engineering::ModelValidationResult> ProjectRepository::getValidationResult(
    std::string_view projectId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_validations.find(std::string(projectId));
    if (it == m_validations.end()) {
        return std::nullopt;
    }
    return it->second;
}

domain::engineering::ProjectSnapshot ProjectRepository::generateSnapshot(
    std::string_view projectId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto key = std::string(projectId);
    const auto it = m_projects.find(key);
    if (it == m_projects.end()) {
        throw std::runtime_error("project not found: " + key);
    }

    const auto& doc = it->second;
    const auto now = nowSec();

    domain::engineering::ProjectSnapshot snapshot;
    snapshot.snapshotId = makeSnapshotId();
    snapshot.projectId = key;
    snapshot.revision = doc.revisionNumber;
    snapshot.model = doc.model;
    snapshot.assetReferences = doc.assetReferences;
    snapshot.createdAt = now;

    m_snapshots[snapshot.snapshotId] = snapshot;
    return snapshot;
}

std::optional<domain::engineering::ProjectSnapshot> ProjectRepository::getSnapshot(
    std::string_view snapshotId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_snapshots.find(std::string(snapshotId));
    if (it == m_snapshots.end()) {
        return std::nullopt;
    }
    return it->second;
}

bool ProjectRepository::archiveProject(std::string_view projectId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto key = std::string(projectId);
    auto it = m_projects.find(key);
    if (it == m_projects.end()) {
        return false;
    }
    it->second.metadata.status = domain::engineering::ProjectStatus::Archived;
    it->second.metadata.updatedAt = nowSec();
    return true;
}

bool ProjectRepository::deleteProject(std::string_view projectId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto key = std::string(projectId);
    // 软删除：标记为归档
    auto it = m_projects.find(key);
    if (it == m_projects.end()) {
        return false;
    }
    it->second.metadata.status = domain::engineering::ProjectStatus::Archived;
    it->second.metadata.updatedAt = nowSec();
    return true;
}

std::string ProjectRepository::makeProjectPath(std::string_view projectId) const
{
    return (m_storageRoot / std::string(projectId) / "project.json").string();
}

std::string ProjectRepository::makeSnapshotId() const
{
    const auto now = std::chrono::system_clock::now();
    const auto tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    ::localtime_s(&tm, &tt);

    std::ostringstream oss;
    oss << "snap_" << std::put_time(&tm, "%Y%m%d_%H%M%S")
        << "_" << std::hex << std::hash<std::string>{}(std::to_string(nowSec()));
    return oss.str();
}

int64_t ProjectRepository::nowSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

}  // namespace huayan::infrastructure::engineering
