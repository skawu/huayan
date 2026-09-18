#include "VersionServiceImpl.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace huayan::service::governanceversion {

namespace {

void requireNotEmpty(std::string_view value, const char* code) {
    if (value.empty()) throw std::runtime_error(code);
}

std::string randomId(std::string_view prefix) {
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    auto h = std::hash<decltype(now)>{}(now);
    std::ostringstream out; out << prefix << '-' << std::hex << h; return out.str();
}

}  // namespace

VersionServiceImpl::VersionServiceImpl(
    std::unique_ptr<application::governance::IVersionRepository> repository)
    : m_repository(std::move(repository)) {
    if (!m_repository) throw std::invalid_argument("VERSION_PARAM_ERROR: repository is null");
}

std::int64_t VersionServiceImpl::nowEpochSec() {
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string VersionServiceImpl::generateId(std::string_view prefix) {
    return randomId(prefix);
}

bool VersionServiceImpl::isVersionFormatValid(std::string_view version) {
    if (version.empty()) return false;
    // Accept semver (x.y.z) or simple numeric versions
    std::regex semver(R"(^\d+\.\d+(\.\d+)?(-[a-zA-Z0-9.]+)?$)");
    return std::regex_match(version.data(), version.data() + version.size(), semver);
}

bool VersionServiceImpl::isComponentTypeValid(std::string_view componentType) {
    static const std::vector<std::string> valid = {
        "service", "runtime-package", "deployment-plan", "runtime-instance",
        "model-contract", "api-contract"
    };
    return std::find(valid.begin(), valid.end(), componentType) != valid.end();
}

bool VersionServiceImpl::isStatusTransitionAllowed(std::string_view current, std::string_view next) {
    if (current == "registered") return next == "active" || next == "deprecated" || next == "blocked" || next == "archived";
    if (current == "active") return next == "deprecated" || next == "blocked" || next == "archived";
    if (current == "deprecated") return next == "active" || next == "blocked" || next == "archived";
    if (current == "blocked") return next == "archived";
    if (current == "archived") return false;
    return false;
}

bool VersionServiceImpl::versionCompare(const std::string& v1, const std::string& op, const std::string& v2) {
    auto parse = [](const std::string& v) -> std::vector<int> {
        std::vector<int> parts; std::string cur;
        for (char c : v) {
            if (c == '.') { parts.push_back(std::stoi(cur)); cur.clear(); }
            else if (std::isdigit(c)) cur += c;
            else break;
        }
        if (!cur.empty()) parts.push_back(std::stoi(cur));
        return parts;
    };
    auto p1 = parse(v1), p2 = parse(v2);
    for (size_t i = 0; i < std::max(p1.size(), p2.size()); ++i) {
        int a = i < p1.size() ? p1[i] : 0;
        int b = i < p2.size() ? p2[i] : 0;
        if (a != b) {
            if (op == "<") return a < b;
            if (op == "<=") return a <= b;
            if (op == ">") return a > b;
            if (op == ">=") return a >= b;
            return false;
        }
    }
    return op == "<=" || op == ">=" || op == "==";
}

// Simple range matching: "1.0-2.0" or comma-separated like "1.0-2.0,3.0-4.0"
bool VersionServiceImpl::versionInRange(const std::string& version, const std::string& range) {
    if (range.empty()) return false;
    std::string r = range;
    size_t pos = 0;
    while (pos < r.size()) {
        auto comma = r.find(',', pos);
        std::string segment = r.substr(pos, comma == std::string::npos ? r.size() - pos : comma - pos);
        auto dash = segment.find('-');
        if (dash != std::string::npos) {
            std::string low = segment.substr(0, dash);
            std::string high = segment.substr(dash + 1);
            if (!low.empty() && versionCompare(version, ">=", low) &&
                !high.empty() && versionCompare(version, "<=", high)) return true;
        } else if (version == segment) return true;
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
    return false;
}

bool VersionServiceImpl::rangesOverlap(const std::string& version, const std::string& rangePattern) {
    return versionInRange(version, rangePattern);
}

void VersionServiceImpl::writeAudit(std::string_view action, std::string_view componentName,
                                     std::string_view version, std::string_view scenario,
                                     std::string_view result, std::string_view operator_) {
    domain::governance::VersionAuditRecord audit;
    audit.auditId = generateId("audit");
    audit.action = std::string(action);
    audit.componentName = std::string(componentName);
    audit.version = std::string(version);
    audit.scenario = std::string(scenario);
    audit.result = std::string(result);
    audit.m_operator = std::string(operator_);
    audit.createdAt = nowEpochSec();
    m_repository->saveVersionAuditRecord(audit);
}

// ═══════════════════════════════════════════════════════════════════
//  RegisterVersion
// ═══════════════════════════════════════════════════════════════════

domain::governance::VersionRecord VersionServiceImpl::registerVersion(
    const domain::governance::RegisterVersionRequest& request) {
    requireNotEmpty(request.componentType, "VERSION_PARAM_ERROR: componentType is empty");
    requireNotEmpty(request.componentName, "VERSION_PARAM_ERROR: componentName is empty");
    requireNotEmpty(request.version, "VERSION_PARAM_ERROR: version is empty");
    requireNotEmpty(request.versionScheme, "VERSION_PARAM_ERROR: versionScheme is empty");
    requireNotEmpty(request.source, "VERSION_PARAM_ERROR: source is empty");
    requireNotEmpty(request.requestedBy, "VERSION_PARAM_ERROR: requestedBy is empty");
    requireNotEmpty(request.idempotencyKey, "VERSION_PARAM_ERROR: idempotencyKey is empty");

    if (!isVersionFormatValid(request.version))
        throw std::runtime_error("VERSION_FORMAT_INVALID: version format is invalid");

    if (!isComponentTypeValid(request.componentType))
        throw std::runtime_error("VERSION_COMPONENT_TYPE_INVALID: component type is invalid");

    // 幂等
    auto existing = m_repository->findRecordByIdempotencyKey(request.idempotencyKey);
    if (existing.has_value()) return *existing;

    const auto now = nowEpochSec();
    domain::governance::VersionRecord record;
    record.versionId = generateId("ver");
    record.componentType = request.componentType;
    record.componentName = request.componentName;
    record.version = request.version;
    record.versionScheme = request.versionScheme;
    record.contractVersion = request.contractVersion;
    record.buildId = request.buildId;
    record.source = request.source;
    record.status = "registered";
    record.metadata = request.metadata;
    record.idempotencyKey = request.idempotencyKey;
    record.createdBy = request.requestedBy;
    record.createdAt = now;
    record.updatedAt = now;

    m_repository->saveVersionRecord(record);
    return record;
}

// ═══════════════════════════════════════════════════════════════════
//  GetVersionRecord & ListVersionRecords
// ═══════════════════════════════════════════════════════════════════

std::optional<domain::governance::VersionRecord> VersionServiceImpl::getVersionRecord(
    std::string_view versionId) const {
    return m_repository->getVersionRecord(versionId);
}

std::vector<domain::governance::VersionRecord> VersionServiceImpl::listVersionRecords(
    std::string_view componentType, std::string_view componentName, std::string_view status) const {
    return m_repository->listVersionRecords(componentType, componentName, status);
}

// ═══════════════════════════════════════════════════════════════════
//  UpdateVersionStatus
// ═══════════════════════════════════════════════════════════════════

domain::governance::VersionRecord VersionServiceImpl::updateVersionStatus(
    const domain::governance::UpdateVersionStatusRequest& request) {
    requireNotEmpty(request.versionId, "VERSION_PARAM_ERROR: versionId is empty");
    requireNotEmpty(request.newStatus, "VERSION_PARAM_ERROR: newStatus is empty");
    requireNotEmpty(request.m_operator, "VERSION_PARAM_ERROR: operator is empty");

    auto record = m_repository->getVersionRecord(request.versionId);
    if (!record.has_value())
        throw std::runtime_error("VERSION_RECORD_NOT_FOUND: version record not found");

    if (!isStatusTransitionAllowed(record->status, request.newStatus))
        throw std::runtime_error("VERSION_RECORD_STATUS_INVALID: cannot transition from " + record->status + " to " + request.newStatus);

    auto oldStatus = record->status;
    record->status = request.newStatus;
    record->updatedAt = nowEpochSec();
    m_repository->saveVersionRecord(*record);

    writeAudit("status_change", record->componentName, record->version, "",
               oldStatus + "->" + request.newStatus, request.m_operator);
    return *record;
}

// ═══════════════════════════════════════════════════════════════════
//  CreateVersionConstraint
// ═══════════════════════════════════════════════════════════════════

domain::governance::VersionConstraint VersionServiceImpl::createVersionConstraint(
    const domain::governance::CreateVersionConstraintRequest& request) {
    requireNotEmpty(request.componentName, "VERSION_PARAM_ERROR: componentName is empty");
    requireNotEmpty(request.createdBy, "VERSION_PARAM_ERROR: createdBy is empty");

    if (request.minVersion.empty() && request.maxVersion.empty() &&
        request.allowedRange.empty() && request.blockedRange.empty())
        throw std::runtime_error("VERSION_CONSTRAINT_INVALID: at least one range must be set");

    const auto now = nowEpochSec();
    domain::governance::VersionConstraint constraint;
    constraint.constraintId = generateId("constraint");
    constraint.componentName = request.componentName;
    constraint.minVersion = request.minVersion;
    constraint.maxVersion = request.maxVersion;
    constraint.allowedRange = request.allowedRange;
    constraint.blockedRange = request.blockedRange;
    constraint.status = "active";
    constraint.createdBy = request.createdBy;
    constraint.createdAt = now;

    m_repository->saveVersionConstraint(constraint);
    return constraint;
}

// ═══════════════════════════════════════════════════════════════════
//  CreateCompatibilityRule
// ═══════════════════════════════════════════════════════════════════

domain::governance::CompatibilityRule VersionServiceImpl::createCompatibilityRule(
    const domain::governance::CreateCompatibilityRuleRequest& request) {
    requireNotEmpty(request.sourceRef.componentType, "VERSION_PARAM_ERROR: sourceRef.componentType is empty");
    requireNotEmpty(request.targetRef.componentType, "VERSION_PARAM_ERROR: targetRef.componentType is empty");
    requireNotEmpty(request.scenario, "VERSION_PARAM_ERROR: scenario is empty");
    requireNotEmpty(request.level, "VERSION_PARAM_ERROR: level is empty");
    requireNotEmpty(request.createdBy, "VERSION_PARAM_ERROR: createdBy is empty");

    static const std::vector<std::string> validLevels = {"compatible", "warning", "deprecated", "blocked"};
    if (std::find(validLevels.begin(), validLevels.end(), request.level) == validLevels.end())
        throw std::runtime_error("VERSION_PARAM_ERROR: invalid compatibility level");

    const auto now = nowEpochSec();
    domain::governance::CompatibilityRule rule;
    rule.ruleId = generateId("rule");
    rule.sourceRef = request.sourceRef;
    rule.targetRef = request.targetRef;
    rule.scenario = request.scenario;
    rule.level = request.level;
    rule.priority = request.priority;
    rule.message = request.message;
    rule.status = "active";
    rule.createdBy = request.createdBy;
    rule.createdAt = now;
    rule.updatedAt = now;

    m_repository->saveCompatibilityRule(rule);

    // 更新矩阵
    auto matrix = m_repository->getCompatibilityMatrix(request.scenario);
    if (!matrix.has_value()) {
        domain::governance::CompatibilityMatrix m;
        m.matrixId = generateId("matrix");
        m.scenario = request.scenario;
        m.updatedAt = now;
        m_repository->saveCompatibilityMatrix(m);
        matrix = m;
    }
    // Re-read and update
    auto updatedMatrix = m_repository->getCompatibilityMatrix(request.scenario);
    if (updatedMatrix.has_value()) {
        updatedMatrix->updatedAt = now;
        m_repository->saveCompatibilityMatrix(*updatedMatrix);
    }

    return rule;
}

// ═══════════════════════════════════════════════════════════════════
//  UpdateCompatibilityRule
// ═══════════════════════════════════════════════════════════════════

domain::governance::CompatibilityRule VersionServiceImpl::updateCompatibilityRule(
    const domain::governance::UpdateCompatibilityRuleRequest& request) {
    requireNotEmpty(request.ruleId, "VERSION_PARAM_ERROR: ruleId is empty");
    requireNotEmpty(request.newStatus, "VERSION_PARAM_ERROR: newStatus is empty");
    requireNotEmpty(request.m_operator, "VERSION_PARAM_ERROR: operator is empty");

    auto rule = m_repository->getCompatibilityRule(request.ruleId);
    if (!rule.has_value())
        throw std::runtime_error("VERSION_RULE_NOT_FOUND: rule not found");

    static const std::vector<std::string> validStatus = {"active", "disabled", "archived"};
    if (std::find(validStatus.begin(), validStatus.end(), request.newStatus) == validStatus.end())
        throw std::runtime_error("VERSION_PARAM_ERROR: invalid rule status");

    auto oldStatus = rule->status;
    rule->status = request.newStatus;
    rule->updatedAt = nowEpochSec();
    m_repository->saveCompatibilityRule(*rule);

    writeAudit("rule_update", rule->ruleId, "", rule->scenario,
               oldStatus + "->" + request.newStatus, request.m_operator);
    return *rule;
}

// ═══════════════════════════════════════════════════════════════════
//  GetCompatibilityMatrix
// ═══════════════════════════════════════════════════════════════════

std::optional<domain::governance::CompatibilityMatrix> VersionServiceImpl::getCompatibilityMatrix(
    std::string_view scenario) const {
    auto matrix = m_repository->getCompatibilityMatrix(scenario);
    if (matrix.has_value()) {
        matrix->rules = m_repository->listCompatibilityRules(scenario);
    }
    return matrix;
}

// ═══════════════════════════════════════════════════════════════════
//  CheckCompatibility
// ═══════════════════════════════════════════════════════════════════

domain::governance::CompatibilityResult VersionServiceImpl::checkCompatibility(
    const domain::governance::CheckCompatibilityRequest& request) {
    requireNotEmpty(request.sourceRef.componentType, "VERSION_PARAM_ERROR: sourceRef.componentType is empty");
    requireNotEmpty(request.targetRef.componentType, "VERSION_PARAM_ERROR: targetRef.componentType is empty");
    requireNotEmpty(request.scenario, "VERSION_PARAM_ERROR: scenario is empty");
    requireNotEmpty(request.requestedBy, "VERSION_PARAM_ERROR: requestedBy is empty");

    const auto now = nowEpochSec();

    domain::governance::CompatibilityResult result;
    result.checkId = generateId("check");
    result.sourceRef = request.sourceRef;
    result.targetRef = request.targetRef;
    result.scenario = request.scenario;
    result.passed = true;
    result.level = "compatible";
    result.checkedAt = now;
    result.summary = "compatible";

    // 获取兼容规则
    auto rules = m_repository->listCompatibilityRules(request.scenario);

    // 按优先级排序
    std::sort(rules.begin(), rules.end(), [](const auto& a, const auto& b) {
        return a.priority > b.priority;
    });

    bool matched = false;
    for (const auto& rule : rules) {
        if (rule.status != "active") continue;
        // 完整 VersionRef 匹配，空字段视为通配
        auto matchField = [](const std::string& ruleVal, const std::string& reqVal) -> bool {
            return ruleVal.empty() || ruleVal == reqVal;
        };
        if (!matchField(rule.sourceRef.componentType, request.sourceRef.componentType)) continue;
        if (!matchField(rule.sourceRef.componentName, request.sourceRef.componentName)) continue;
        if (!matchField(rule.sourceRef.version, request.sourceRef.version)) continue;
        if (!matchField(rule.sourceRef.contractVersion, request.sourceRef.contractVersion)) continue;
        if (!matchField(rule.targetRef.componentType, request.targetRef.componentType)) continue;
        if (!matchField(rule.targetRef.componentName, request.targetRef.componentName)) continue;
        if (!matchField(rule.targetRef.version, request.targetRef.version)) continue;
        if (!matchField(rule.targetRef.contractVersion, request.targetRef.contractVersion)) continue;

        matched = true;
        result.matchedRuleIds.push_back(rule.ruleId);

        if (rule.level == "compatible") {
            result.level = "compatible";
            result.summary = "compatible";
        } else if (rule.level == "warning") {
            result.level = "warning";
            result.warnings.push_back(rule.message.empty() ? "compatibility warning" : rule.message);
            result.summary = "compatible_with_warnings";
        } else if (rule.level == "deprecated") {
            if (result.level != "blocked") {
                result.level = "deprecated";
                result.warnings.push_back(rule.message.empty() ? "deprecated version" : rule.message);
                result.summary = "compatible_with_warnings";
            }
        } else if (rule.level == "blocked") {
            result.passed = false;
            result.level = "blocked";
            result.errors.push_back(rule.message.empty() ? "compatibility blocked" : rule.message);
            result.summary = "blocked";
            break; // Blocked is terminal
        }
    }

    // 未命中规则时按 defaultUnknownCompatibility 默认 blocked 处理
    if (!matched) {
        result.passed = false;
        result.level = "blocked";
        result.errors.push_back("VERSION_COMPATIBILITY_FAILED: no matching rule found, default blocked");
        result.summary = "default_blocked";
    }

    // 写入审计
    writeAudit("compatibility_check", request.sourceRef.componentName,
               request.sourceRef.version, request.scenario,
               result.passed ? result.level : "blocked", request.requestedBy);

    return result;
}

// ═══════════════════════════════════════════════════════════════════
//  CheckUpgradeConstraint
// ═══════════════════════════════════════════════════════════════════

domain::governance::UpgradeConstraintResult VersionServiceImpl::checkUpgradeConstraint(
    const domain::governance::CheckUpgradeConstraintRequest& request) {
    requireNotEmpty(request.componentName, "VERSION_PARAM_ERROR: componentName is empty");
    requireNotEmpty(request.currentVersion, "VERSION_PARAM_ERROR: currentVersion is empty");
    requireNotEmpty(request.targetVersion, "VERSION_PARAM_ERROR: targetVersion is empty");
    requireNotEmpty(request.scenario, "VERSION_PARAM_ERROR: scenario is empty");
    requireNotEmpty(request.m_operator, "VERSION_PARAM_ERROR: operator is empty");

    const auto now = nowEpochSec();

    domain::governance::UpgradeConstraintResult result;
    result.checkId = generateId("upgrade");
    result.componentName = request.componentName;
    result.currentVersion = request.currentVersion;
    result.targetVersion = request.targetVersion;
    result.scenario = request.scenario;
    result.passed = true;
    result.checkedAt = now;
    result.summary = "upgrade_allowed";

    // targetVersion must be greater than currentVersion
    if (!versionCompare(request.targetVersion, ">", request.currentVersion)) {
        result.passed = false;
        result.errors.push_back("target version must be greater than current version");
        result.summary = "upgrade_blocked";
        writeAudit("upgrade_check", request.componentName,
                   request.currentVersion + "->" + request.targetVersion,
                   request.scenario, "blocked", request.m_operator);
        return result;
    }

    // 应用 VersionConstraint
    auto constraints = m_repository->findConstraintsByComponent(request.componentName);
    for (const auto& c : constraints) {
        if (c.status != "active") continue;

        // blockedRange 命中
        if (!c.blockedRange.empty() && rangesOverlap(request.targetVersion, c.blockedRange)) {
            result.passed = false;
            result.errors.push_back("VERSION_UPGRADE_BLOCKED: target version is in blocked range");
            result.summary = "upgrade_blocked";
            writeAudit("upgrade_check", request.componentName,
                       request.currentVersion + "->" + request.targetVersion,
                       request.scenario, "blocked", request.m_operator);
            return result;
        }

        // minVersion
        if (!c.minVersion.empty() && versionCompare(request.targetVersion, "<", c.minVersion)) {
            result.passed = false;
            result.errors.push_back("VERSION_UPGRADE_BLOCKED: target version is below minVersion");
            result.summary = "upgrade_blocked";
            writeAudit("upgrade_check", request.componentName,
                       request.currentVersion + "->" + request.targetVersion,
                       request.scenario, "blocked", request.m_operator);
            return result;
        }

        // maxVersion
        if (!c.maxVersion.empty() && versionCompare(request.targetVersion, ">", c.maxVersion)) {
            result.passed = false;
            result.errors.push_back("VERSION_UPGRADE_BLOCKED: target version exceeds maxVersion");
            result.summary = "upgrade_blocked";
            writeAudit("upgrade_check", request.componentName,
                       request.currentVersion + "->" + request.targetVersion,
                       request.scenario, "blocked", request.m_operator);
            return result;
        }

        // allowedRange: targetVersion must be within allowedRange
        if (!c.allowedRange.empty() && !rangesOverlap(request.targetVersion, c.allowedRange)) {
            result.passed = false;
            result.errors.push_back("VERSION_UPGRADE_BLOCKED: target version not in allowed range");
            result.summary = "upgrade_blocked";
            writeAudit("upgrade_check", request.componentName,
                       request.currentVersion + "->" + request.targetVersion,
                       request.scenario, "blocked", request.m_operator);
            return result;
        }
    }

    result.summary = "upgrade_allowed";
    writeAudit("upgrade_check", request.componentName,
               request.currentVersion + "->" + request.targetVersion,
               request.scenario, "allowed", request.m_operator);
    return result;
}

// ═══════════════════════════════════════════════════════════════════
//  ListVersionAuditRecords
// ═══════════════════════════════════════════════════════════════════

std::vector<domain::governance::VersionAuditRecord> VersionServiceImpl::listVersionAuditRecords(
    std::string_view componentName, std::string_view action) const {
    return m_repository->listVersionAuditRecords(componentName, action);
}

// ═══════════════════════════════════════════════════════════════════
//  ArchiveVersionRecord
// ═══════════════════════════════════════════════════════════════════

domain::governance::VersionArchiveRecord VersionServiceImpl::archiveVersionRecord(
    const domain::governance::ArchiveVersionRecordRequest& request) {
    requireNotEmpty(request.versionId, "VERSION_PARAM_ERROR: versionId is empty");
    requireNotEmpty(request.archivedBy, "VERSION_PARAM_ERROR: archivedBy is empty");

    auto record = m_repository->getVersionRecord(request.versionId);
    if (!record.has_value())
        throw std::runtime_error("VERSION_RECORD_NOT_FOUND: version record not found");

    if (!isStatusTransitionAllowed(record->status, "archived"))
        throw std::runtime_error("VERSION_RECORD_STATUS_INVALID: cannot archive in current state");

    const auto now = nowEpochSec();
    record->status = "archived";
    record->updatedAt = now;
    m_repository->saveVersionRecord(*record);

    domain::governance::VersionArchiveRecord archive;
    archive.archiveId = generateId("archive");
    archive.versionId = std::string(request.versionId);
    archive.archivedBy = std::string(request.archivedBy);
    archive.archivedAt = now;
    archive.success = true;
    m_repository->saveVersionArchiveRecord(archive);

    writeAudit("archive", record->componentName, record->version, "", "archived", request.archivedBy);
    return archive;
}

}  // namespace huayan::service::governanceversion
