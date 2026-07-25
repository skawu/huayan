#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace huayan::domain::engineering {

// ── 校验 ──
enum class ValidationSeverity { Info = 0, Warning = 1, Error = 2, Blocker = 3 };

struct ValidationItem {
    ValidationSeverity severity{ValidationSeverity::Info};
    std::string code, category, message, sourceId, suggestion;
};

struct ModelValidationResult {
    std::string projectId, summary;
    int revision{0};
    std::vector<ValidationItem> blockers, errors, warnings, suggestions;
    bool valid{true};
};
inline bool isValidationPassed(const ModelValidationResult& r) { return r.valid && r.blockers.empty(); }

// ── 工程模型子类型 ──
struct ModelPage {
    std::string id, title, layoutPath;
    std::vector<std::string> componentIds;
};

struct ModelAction {
    std::string id, name, actionType, targetId;
};

struct ModelRule {
    std::string id, name, ruleType, expression;
};

struct ModelAlarm {
    std::string id, name, sourceTagId, condition, severity, status;
    std::string createdBy, updatedBy;
    int64_t createdAt{0}, updatedAt{0};
};

struct ModelObject {
    std::string id, name, type;
    std::string parentId;
};

struct ModelTagBinding {
    std::string id, tagId, objectId, adapterId, bindingType, targetId, expression, propertyName;
};

struct ModelTrendConfig {
    std::string id, trendName, tagId, interval, retention;
    int sampleIntervalMs{1000};
    int64_t retentionPeriodSec{86400};
};

struct AdapterMapping {
    std::string id, adapterId, adapterType, protocol, config;
    std::vector<std::string> mappedTagIds;
};

// ── 资产引用 ──
struct AssetReferenceItem {
    std::string assetId, assetVersion, packageId;
};

struct DeploymentProfileRef {
    std::string profileId, profileVersion;
};

// ── 修订 ──
struct ProjectRevision {
    int revision{0};
    std::string createdBy, changeSummary;
    int64_t createdAt{0};
    int preChangeRevision{0};
};

// ── 工程模型根 ──
struct ProjectModel {
    std::string projectId;
    std::vector<ModelPage> pages;
    std::vector<ModelAction> actions;
    std::vector<ModelRule> rules;
    std::vector<ModelAlarm> alarms;
    std::vector<ModelObject> objects;
    std::vector<ModelTagBinding> tagBindings;
    std::vector<ModelTrendConfig> trendConfigs;
    std::vector<AdapterMapping> adapterMappings;
};

enum class ProjectStatus { Draft = 0, Active = 1, Archived = 2 };

struct ProjectId { std::string value; };

struct ProjectMetadata {
    ProjectId id;
    std::string projectId, name, description;
    std::string createdBy, updatedBy;
    int64_t createdAt{0}, updatedAt{0};
    ProjectStatus status{ProjectStatus::Draft};
    std::string version;
    std::string industry, scenario;
};

// ── 工程文档 ──
struct ProjectDocument {
    ProjectMetadata metadata;
    ProjectModel model;
    std::vector<AssetReferenceItem> assetReferences;
    DeploymentProfileRef deploymentProfileRef;
    std::vector<ProjectRevision> revisions;
    int revisionNumber{0};
};

// ── 工程状态快照 ──
struct ProjectStatusSnapshot {
    std::string projectId;
    ProjectStatus status{ProjectStatus::Draft};
    int currentRevision{0};
    int64_t lastModified{0};
    bool hasErrors{false};
};

// ── 工程快照 ──
struct ProjectSnapshot {
    std::string snapshotId, projectId;
    int revision{0};
    int64_t createdAt{0};
    std::string createdBy, summary;
    std::string size;
    ProjectModel model;
    std::vector<AssetReferenceItem> assetReferences;
    ProjectDocument document;
};

}  // namespace huayan::domain::engineering
