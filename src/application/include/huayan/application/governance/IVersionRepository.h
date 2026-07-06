#pragma once

#include <huayan/domain/governance/VersionModels.h>

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::governance {

class IVersionRepository {
public:
    virtual ~IVersionRepository() = default;

    // ── VersionRecord ───────────────────────────────────

    virtual void saveVersionRecord(const domain::governance::VersionRecord& record) = 0;
    [[nodiscard]] virtual std::optional<domain::governance::VersionRecord> getVersionRecord(
        std::string_view versionId) const = 0;
    [[nodiscard]] virtual std::vector<domain::governance::VersionRecord> listVersionRecords(
        std::string_view componentType,
        std::string_view componentName,
        std::string_view status) const = 0;
    [[nodiscard]] virtual std::optional<domain::governance::VersionRecord> findRecordByIdempotencyKey(
        std::string_view idempotencyKey) const = 0;

    // ── VersionConstraint ───────────────────────────────

    virtual void saveVersionConstraint(const domain::governance::VersionConstraint& constraint) = 0;
    [[nodiscard]] virtual std::optional<domain::governance::VersionConstraint> getVersionConstraint(
        std::string_view constraintId) const = 0;
    [[nodiscard]] virtual std::vector<domain::governance::VersionConstraint> findConstraintsByComponent(
        std::string_view componentName) const = 0;

    // ── CompatibilityRule ───────────────────────────────

    virtual void saveCompatibilityRule(const domain::governance::CompatibilityRule& rule) = 0;
    [[nodiscard]] virtual std::optional<domain::governance::CompatibilityRule> getCompatibilityRule(
        std::string_view ruleId) const = 0;
    [[nodiscard]] virtual std::vector<domain::governance::CompatibilityRule> listCompatibilityRules(
        std::string_view scenario) const = 0;

    // ── CompatibilityMatrix ─────────────────────────────

    virtual void saveCompatibilityMatrix(const domain::governance::CompatibilityMatrix& matrix) = 0;
    [[nodiscard]] virtual std::optional<domain::governance::CompatibilityMatrix> getCompatibilityMatrix(
        std::string_view scenario) const = 0;

    // ── VersionAuditRecord ──────────────────────────────

    virtual void saveVersionAuditRecord(const domain::governance::VersionAuditRecord& record) = 0;
    [[nodiscard]] virtual std::vector<domain::governance::VersionAuditRecord> listVersionAuditRecords(
        std::string_view componentName,
        std::string_view action) const = 0;

    // ── VersionArchiveRecord ────────────────────────────

    virtual void saveVersionArchiveRecord(const domain::governance::VersionArchiveRecord& record) = 0;
    [[nodiscard]] virtual std::optional<domain::governance::VersionArchiveRecord> getVersionArchiveRecord(
        std::string_view archiveId) const = 0;
};

}  // namespace huayan::application::governance
