#pragma once

#include <huayan/application/governance/IVersionService.h>
#include <huayan/application/governance/IVersionRepository.h>

#include <memory>
#include <string_view>

namespace huayan::service::governanceversion {

class VersionServiceImpl final : public application::governance::IVersionService {
public:
    explicit VersionServiceImpl(
        std::unique_ptr<application::governance::IVersionRepository> repository);

    ~VersionServiceImpl() override = default;
    VersionServiceImpl(const VersionServiceImpl&) = delete;
    VersionServiceImpl& operator=(const VersionServiceImpl&) = delete;

    domain::governance::VersionRecord registerVersion(
        const domain::governance::RegisterVersionRequest& request) override;

    std::optional<domain::governance::VersionRecord> getVersionRecord(
        std::string_view versionId) const override;

    std::vector<domain::governance::VersionRecord> listVersionRecords(
        std::string_view componentType,
        std::string_view componentName,
        std::string_view status) const override;

    domain::governance::VersionRecord updateVersionStatus(
        const domain::governance::UpdateVersionStatusRequest& request) override;

    domain::governance::VersionConstraint createVersionConstraint(
        const domain::governance::CreateVersionConstraintRequest& request) override;

    domain::governance::CompatibilityRule createCompatibilityRule(
        const domain::governance::CreateCompatibilityRuleRequest& request) override;

    domain::governance::CompatibilityRule updateCompatibilityRule(
        const domain::governance::UpdateCompatibilityRuleRequest& request) override;

    std::optional<domain::governance::CompatibilityMatrix> getCompatibilityMatrix(
        std::string_view scenario) const override;

    domain::governance::CompatibilityResult checkCompatibility(
        const domain::governance::CheckCompatibilityRequest& request) override;

    domain::governance::UpgradeConstraintResult checkUpgradeConstraint(
        const domain::governance::CheckUpgradeConstraintRequest& request) override;

    std::vector<domain::governance::VersionAuditRecord> listVersionAuditRecords(
        std::string_view componentName,
        std::string_view action) const override;

    domain::governance::VersionArchiveRecord archiveVersionRecord(
        const domain::governance::ArchiveVersionRecordRequest& request) override;

private:
    std::unique_ptr<application::governance::IVersionRepository> m_repository;

    static std::string generateId(std::string_view prefix);
    static std::int64_t nowEpochSec();
    static bool isVersionFormatValid(std::string_view version);
    static bool isComponentTypeValid(std::string_view componentType);
    static bool isStatusTransitionAllowed(std::string_view current, std::string_view next);
    static bool versionCompare(const std::string& v1, const std::string& op, const std::string& v2);
    static bool versionInRange(const std::string& version, const std::string& range);
    static bool rangesOverlap(const std::string& version, const std::string& rangePattern);

    void writeAudit(std::string_view action, std::string_view componentName,
                    std::string_view version, std::string_view scenario,
                    std::string_view result, std::string_view operator_);
};

}  // namespace huayan::service::governanceversion
