#pragma once

#include <huayan/domain/governance/VersionModels.h>

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::governance {

class IVersionService {
public:
    virtual ~IVersionService() = default;

    [[nodiscard]] virtual domain::governance::VersionRecord registerVersion(
        const domain::governance::RegisterVersionRequest& request) = 0;

    [[nodiscard]] virtual std::optional<domain::governance::VersionRecord> getVersionRecord(
        std::string_view versionId) const = 0;

    [[nodiscard]] virtual std::vector<domain::governance::VersionRecord> listVersionRecords(
        std::string_view componentType,
        std::string_view componentName,
        std::string_view status) const = 0;

    [[nodiscard]] virtual domain::governance::VersionRecord updateVersionStatus(
        const domain::governance::UpdateVersionStatusRequest& request) = 0;

    [[nodiscard]] virtual domain::governance::VersionConstraint createVersionConstraint(
        const domain::governance::CreateVersionConstraintRequest& request) = 0;

    [[nodiscard]] virtual domain::governance::CompatibilityRule createCompatibilityRule(
        const domain::governance::CreateCompatibilityRuleRequest& request) = 0;

    [[nodiscard]] virtual domain::governance::CompatibilityRule updateCompatibilityRule(
        const domain::governance::UpdateCompatibilityRuleRequest& request) = 0;

    [[nodiscard]] virtual std::optional<domain::governance::CompatibilityMatrix> getCompatibilityMatrix(
        std::string_view scenario) const = 0;

    [[nodiscard]] virtual domain::governance::CompatibilityResult checkCompatibility(
        const domain::governance::CheckCompatibilityRequest& request) = 0;

    [[nodiscard]] virtual domain::governance::UpgradeConstraintResult checkUpgradeConstraint(
        const domain::governance::CheckUpgradeConstraintRequest& request) = 0;

    [[nodiscard]] virtual std::vector<domain::governance::VersionAuditRecord> listVersionAuditRecords(
        std::string_view componentName,
        std::string_view action) const = 0;

    [[nodiscard]] virtual domain::governance::VersionArchiveRecord archiveVersionRecord(
        const domain::governance::ArchiveVersionRecordRequest& request) = 0;
};

}  // namespace huayan::application::governance
