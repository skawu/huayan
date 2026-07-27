#pragma once

#include <huayan/application/engineering/IDeploymentRepository.h>

#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>

namespace huayan::infrastructure::engineering {

class DeploymentRepository final : public application::engineering::IDeploymentRepository {
public:
    explicit DeploymentRepository(std::filesystem::path profileRoot,
                                    std::filesystem::path planRoot,
                                    std::filesystem::path recordRoot,
                                    std::filesystem::path instanceRoot);
    ~DeploymentRepository() override = default;

    // ── IDeploymentRepository ─────────────────────────────

    void saveDeploymentProfile(const domain::engineering::DeploymentProfile& profile) override;
    std::optional<domain::engineering::DeploymentProfile> getDeploymentProfile(
        std::string_view profileId) const override;
    std::vector<domain::engineering::DeploymentProfile> listDeploymentProfiles() const override;

    void saveDeploymentPlan(const domain::engineering::DeploymentPlan& plan) override;
    std::optional<domain::engineering::DeploymentPlan> getDeploymentPlan(
        std::string_view planId) const override;
    std::vector<domain::engineering::DeploymentPlan> listDeploymentPlans() const override;
    std::optional<domain::engineering::DeploymentPlan> findPlanByIdempotencyKey(
        std::string_view idempotencyKey) const override;

    void saveRollbackPlan(const domain::engineering::RollbackPlan& plan) override;
    std::optional<domain::engineering::RollbackPlan> getRollbackPlan(
        std::string_view rollbackPlanId) const override;

    void saveValidationResult(std::string_view planId,
                                const domain::engineering::DeploymentValidationResult& result) override;
    std::optional<domain::engineering::DeploymentValidationResult> getValidationResult(
        std::string_view planId) const override;

    void saveDeploymentRecord(const domain::engineering::DeploymentRecord& record) override;
    std::optional<domain::engineering::DeploymentRecord> getDeploymentRecord(
        std::string_view deploymentId) const override;
    std::vector<domain::engineering::DeploymentRecord> listDeploymentRecords() const override;
    void archiveDeploymentRecord(std::string_view deploymentId) override;

    void saveRollbackRecord(const domain::engineering::RollbackRecord& record) override;
    std::optional<domain::engineering::RollbackRecord> getRollbackRecord(
        std::string_view rollbackId) const override;

    void saveServiceInstance(const domain::engineering::ServiceInstance& instance) override;
    std::optional<domain::engineering::ServiceInstance> getServiceInstance(
        std::string_view instanceId) const override;
    std::vector<domain::engineering::ServiceInstance> listServiceInstances(
        std::string_view profileId,
        std::string_view nodeId,
        std::string_view serviceName,
        std::string_view status) const override;

    static std::string escapeJson(const std::string& value);

private:
    std::filesystem::path m_profileRoot;
    std::filesystem::path m_planRoot;
    std::filesystem::path m_recordRoot;
    std::filesystem::path m_instanceRoot;

    std::unordered_map<std::string, domain::engineering::DeploymentProfile> m_profiles;
    std::unordered_map<std::string, domain::engineering::DeploymentPlan> m_plans;
    std::unordered_map<std::string, domain::engineering::RollbackPlan> m_rollbackPlans;
    std::unordered_map<std::string, domain::engineering::DeploymentValidationResult> m_validations;
    std::unordered_map<std::string, domain::engineering::DeploymentRecord> m_records;
    std::unordered_map<std::string, domain::engineering::RollbackRecord> m_rollbackRecords;
    std::unordered_map<std::string, domain::engineering::ServiceInstance> m_instances;

    mutable std::mutex m_mutex;

    void loadFromDisk();
    void atomicWrite(const std::filesystem::path& path, const std::string& content) const;

    std::filesystem::path profilePath(std::string_view profileId) const;
    std::filesystem::path planDir(std::string_view planId) const;
    std::filesystem::path planJsonPath(std::string_view planId) const;
    std::filesystem::path rollbackPlanPath(std::string_view planId) const;
    std::filesystem::path validationPath(std::string_view planId) const;
    std::filesystem::path recordDir(std::string_view deploymentId) const;
    std::filesystem::path recordJsonPath(std::string_view deploymentId) const;
    std::filesystem::path stepRecordsPath(std::string_view deploymentId) const;
    std::filesystem::path instancePath(std::string_view instanceId) const;
    std::filesystem::path rollbackDir(std::string_view rollbackId) const;
    std::filesystem::path rollbackJsonPath(std::string_view rollbackId) const;
    std::filesystem::path rollbackStepRecordsPath(std::string_view rollbackId) const;

    static void validateId(std::string_view id, const char* label);

    static std::string serializeProfile(const domain::engineering::DeploymentProfile& p);
    static domain::engineering::DeploymentProfile deserializeProfile(const std::string& json);

    static std::string serializePlan(const domain::engineering::DeploymentPlan& p);
    static domain::engineering::DeploymentPlan deserializePlan(const std::string& json);

    static std::string serializeRollbackPlan(const domain::engineering::RollbackPlan& p);
    static domain::engineering::RollbackPlan deserializeRollbackPlan(const std::string& json);

    static std::string serializeValidation(const domain::engineering::DeploymentValidationResult& r);
    static domain::engineering::DeploymentValidationResult deserializeValidation(const std::string& json);

    static std::string serializeRecord(const domain::engineering::DeploymentRecord& r);
    static domain::engineering::DeploymentRecord deserializeRecord(const std::string& json);

    static std::string serializeStepRecords(const std::vector<domain::engineering::DeploymentStepRecord>& steps);
    static std::vector<domain::engineering::DeploymentStepRecord> deserializeStepRecords(const std::string& json);

    static std::string serializeRollbackRecord(const domain::engineering::RollbackRecord& r);
    static domain::engineering::RollbackRecord deserializeRollbackRecord(const std::string& json);

    static std::string serializeInstance(const domain::engineering::ServiceInstance& inst);
    static domain::engineering::ServiceInstance deserializeInstance(const std::string& json);
};

}  // namespace huayan::infrastructure::engineering
