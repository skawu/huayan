#pragma once

#include <huayan/application/governance/IVersionRepository.h>

#include <filesystem>
#include <string>
#include <unordered_map>

namespace huayan::infrastructure::governance {

class VersionRepository final : public application::governance::IVersionRepository {
public:
    explicit VersionRepository(std::filesystem::path recordRoot,
                                std::filesystem::path constraintRoot,
                                std::filesystem::path ruleRoot,
                                std::filesystem::path matrixRoot,
                                std::filesystem::path auditRoot,
                                std::filesystem::path archiveRoot);
    ~VersionRepository() override = default;

    void saveVersionRecord(const domain::governance::VersionRecord& record) override;
    std::optional<domain::governance::VersionRecord> getVersionRecord(
        std::string_view versionId) const override;
    std::vector<domain::governance::VersionRecord> listVersionRecords(
        std::string_view componentType,
        std::string_view componentName,
        std::string_view status) const override;
    std::optional<domain::governance::VersionRecord> findRecordByIdempotencyKey(
        std::string_view idempotencyKey) const override;

    void saveVersionConstraint(const domain::governance::VersionConstraint& constraint) override;
    std::optional<domain::governance::VersionConstraint> getVersionConstraint(
        std::string_view constraintId) const override;
    std::vector<domain::governance::VersionConstraint> findConstraintsByComponent(
        std::string_view componentName) const override;

    void saveCompatibilityRule(const domain::governance::CompatibilityRule& rule) override;
    std::optional<domain::governance::CompatibilityRule> getCompatibilityRule(
        std::string_view ruleId) const override;
    std::vector<domain::governance::CompatibilityRule> listCompatibilityRules(
        std::string_view scenario) const override;

    void saveCompatibilityMatrix(const domain::governance::CompatibilityMatrix& matrix) override;
    std::optional<domain::governance::CompatibilityMatrix> getCompatibilityMatrix(
        std::string_view scenario) const override;

    void saveVersionAuditRecord(const domain::governance::VersionAuditRecord& record) override;
    std::vector<domain::governance::VersionAuditRecord> listVersionAuditRecords(
        std::string_view componentName,
        std::string_view action) const override;

    void saveVersionArchiveRecord(const domain::governance::VersionArchiveRecord& record) override;
    std::optional<domain::governance::VersionArchiveRecord> getVersionArchiveRecord(
        std::string_view archiveId) const override;

    static std::string escapeJson(const std::string& value);

private:
    std::filesystem::path m_recordRoot;
    std::filesystem::path m_constraintRoot;
    std::filesystem::path m_ruleRoot;
    std::filesystem::path m_matrixRoot;
    std::filesystem::path m_auditRoot;
    std::filesystem::path m_archiveRoot;

    std::unordered_map<std::string, domain::governance::VersionRecord> m_records;
    std::unordered_map<std::string, domain::governance::VersionConstraint> m_constraints;
    std::unordered_map<std::string, domain::governance::CompatibilityRule> m_rules;
    std::unordered_map<std::string, domain::governance::CompatibilityMatrix> m_matrices;
    std::vector<domain::governance::VersionAuditRecord> m_audits;
    std::unordered_map<std::string, domain::governance::VersionArchiveRecord> m_archives;

    void loadFromDisk();

    static void validateId(std::string_view id, const char* label);
    void atomicWrite(const std::filesystem::path& path, const std::string& content) const;

    std::filesystem::path recordPath(std::string_view versionId) const;
    std::filesystem::path constraintPath(std::string_view constraintId) const;
    std::filesystem::path rulePath(std::string_view ruleId) const;
    std::filesystem::path matrixPath(std::string_view scenario) const;
    std::filesystem::path auditPath(std::string_view auditId) const;
    std::filesystem::path archivePath(std::string_view archiveId) const;

    static std::string serializeRecord(const domain::governance::VersionRecord& r);
    static domain::governance::VersionRecord deserializeRecord(const std::string& json);
    static std::string serializeConstraint(const domain::governance::VersionConstraint& c);
    static domain::governance::VersionConstraint deserializeConstraint(const std::string& json);
    static std::string serializeRule(const domain::governance::CompatibilityRule& r);
    static domain::governance::CompatibilityRule deserializeRule(const std::string& json);
    static std::string serializeMatrix(const domain::governance::CompatibilityMatrix& m);
    static domain::governance::CompatibilityMatrix deserializeMatrix(const std::string& json);
    static std::string serializeAudit(const domain::governance::VersionAuditRecord& a);
    static domain::governance::VersionAuditRecord deserializeAudit(const std::string& json);
    static std::string serializeArchive(const domain::governance::VersionArchiveRecord& a);
    static domain::governance::VersionArchiveRecord deserializeArchive(const std::string& json);
};

}  // namespace huayan::infrastructure::governance
