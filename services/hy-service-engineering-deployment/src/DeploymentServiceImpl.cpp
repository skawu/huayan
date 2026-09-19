#include "DeploymentServiceImpl.h"

#include <chrono>
#include <sstream>
#include <stdexcept>

namespace huayan::service::engineeringdeployment {

namespace {

void requireNotEmpty(std::string_view value, const char* code)
{
    if (value.empty()) throw std::runtime_error(code);
}

std::string randomId(std::string_view prefix)
{
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    auto h = std::hash<decltype(now)>{}(now);
    std::ostringstream out;
    out << prefix << '-' << std::hex << h;
    return out.str();
}

}  // namespace

DeploymentServiceImpl::DeploymentServiceImpl(
    std::unique_ptr<application::engineering::IDeploymentRepository> repository,
    std::unique_ptr<application::engineering::IPackageServiceClient> packageClient,
    std::unique_ptr<application::engineering::IDeploymentExecutor> executor)
    : m_repository(std::move(repository))
    , m_packageClient(std::move(packageClient))
    , m_executor(std::move(executor))
{
    if (!m_repository)
        throw std::invalid_argument("DEPLOYMENT_PARAM_ERROR: repository is null");
    if (!m_packageClient)
        throw std::invalid_argument("DEPLOYMENT_PARAM_ERROR: packageClient is null");
    if (!m_executor)
        throw std::invalid_argument("DEPLOYMENT_PARAM_ERROR: executor is null");
}

std::int64_t DeploymentServiceImpl::nowEpochSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string DeploymentServiceImpl::generateId(std::string_view prefix)
{
    return randomId(prefix);
}

std::string DeploymentServiceImpl::computePlanHash(const domain::engineering::DeploymentPlan& plan)
{
    std::ostringstream oss;
    oss << plan.packageId << "|" << plan.packageVersion << "|" << plan.profileId;
    for (const auto& ref : plan.targetRefs)
        oss << "|" << ref.nodeId << ":" << ref.instanceId;
    auto h = std::hash<std::string>{}(oss.str());
    std::ostringstream out;
    out << std::hex << h;
    return out.str();
}

// ═══════════════════════════════════════════════════════════════════
//  DeploymentProfile
// ═══════════════════════════════════════════════════════════════════

domain::engineering::DeploymentProfile DeploymentServiceImpl::createDeploymentProfile(
    const domain::engineering::CreateDeploymentProfileRequest& request)
{
    requireNotEmpty(request.profileName, "DEPLOYMENT_PARAM_ERROR: profileName is empty");
    requireNotEmpty(request.createdBy, "DEPLOYMENT_PARAM_ERROR: createdBy is empty");

    const auto now = nowEpochSec();
    domain::engineering::DeploymentProfile profile;
    profile.profileId = generateId("profile");
    profile.profileName = request.profileName;
    profile.nodes = request.nodes;
    profile.serviceInstances = request.serviceInstances;
    profile.directories = request.directories;
    profile.ports = request.ports;
    profile.resourceLimits = request.resourceLimits;
    profile.createdBy = request.createdBy;
    profile.createdAt = now;
    profile.updatedAt = now;

    m_repository->saveDeploymentProfile(profile);
    return profile;
}

std::optional<domain::engineering::DeploymentProfile> DeploymentServiceImpl::getDeploymentProfile(
    std::string_view profileId) const
{
    return m_repository->getDeploymentProfile(profileId);
}

std::vector<domain::engineering::DeploymentProfile> DeploymentServiceImpl::listDeploymentProfiles() const
{
    return m_repository->listDeploymentProfiles();
}

// ═══════════════════════════════════════════════════════════════════
//  DeploymentPlan
// ═══════════════════════════════════════════════════════════════════

domain::engineering::DeploymentPlan DeploymentServiceImpl::createDeploymentPlan(
    const domain::engineering::CreateDeploymentPlanRequest& request)
{
    requireNotEmpty(request.packageId, "DEPLOYMENT_PARAM_ERROR: packageId is empty");
    requireNotEmpty(request.profileId, "DEPLOYMENT_PARAM_ERROR: profileId is empty");
    requireNotEmpty(request.requestedBy, "DEPLOYMENT_PARAM_ERROR: requestedBy is empty");

    // 幂等性
    if (!request.idempotencyKey.empty()) {
        auto existing = m_repository->findPlanByIdempotencyKey(request.idempotencyKey);
        if (existing.has_value()) return *existing;
    }

    // 获取发布包
    auto pkg = m_packageClient->getRuntimePackage(request.packageId);
    if (!pkg.has_value())
        throw std::runtime_error("DEPLOYMENT_PACKAGE_NOT_FOUND: runtime package not found");

    // 校验发布包状态
    if (pkg->status != "built" && pkg->status != "exported")
        throw std::runtime_error("DEPLOYMENT_PACKAGE_STATUS_INVALID: package status not deployable");

    // 校验发布包
    auto pkgValidation = m_packageClient->validateRuntimePackage(request.packageId);
    if (!pkgValidation.passed)
        throw std::runtime_error("DEPLOYMENT_PACKAGE_INVALID: package validation failed");

    // 获取部署配置
    auto profile = m_repository->getDeploymentProfile(request.profileId);
    if (!profile.has_value())
        throw std::runtime_error("DEPLOYMENT_PROFILE_NOT_FOUND: profile not found");

    // 校验目标引用不为空
    if (request.targetRefs.empty())
        throw std::runtime_error("DEPLOYMENT_TARGET_INVALID: targetRefs is empty");

    // 校验目标节点
    for (const auto& ref : request.targetRefs) {
        bool nodeFound = false;
        for (const auto& node : profile->nodes) {
            if (node.nodeId == ref.nodeId) { nodeFound = true; break; }
        }
        if (!nodeFound)
            throw std::runtime_error("DEPLOYMENT_NODE_NOT_FOUND: node " + ref.nodeId + " not found in profile");

        bool instanceMatch = false;
        for (const auto& si : profile->serviceInstances) {
            if (si.instanceId == ref.instanceId && si.nodeId == ref.nodeId)
                { instanceMatch = true; break; }
        }
        if (!instanceMatch && !ref.instanceId.empty())
            throw std::runtime_error("DEPLOYMENT_TARGET_INVALID: instance " + ref.instanceId + " not found");
    }

    // 校验目录策略
    if (profile->directories.runtimeRoot.empty() && profile->directories.packageRoot.empty())
        throw std::runtime_error("DEPLOYMENT_PROFILE_INVALID: directories.runtimeRoot or packageRoot must be set");

    const auto now = nowEpochSec();

    // 生成步骤
    std::vector<domain::engineering::DeploymentStep> steps;
    int stepNum = 0;
    for (const auto& ref : request.targetRefs) {
        domain::engineering::DeploymentStep step;
        step.stepId = "step-" + std::to_string(++stepNum);
        step.stepType = "deploy_package";
        step.nodeId = ref.nodeId;
        step.instanceId = ref.instanceId;
        step.packageId = request.packageId;
        // 使用 profile.directories 生成 targetPath
        if (!profile->directories.runtimeRoot.empty())
            step.targetPath = profile->directories.runtimeRoot + "/" + ref.serviceName;
        else
            step.targetPath = profile->directories.packageRoot + "/" + ref.serviceName;
        step.timeoutSec = 300;
        steps.push_back(std::move(step));
    }

    // 生成回滚计划（反向步骤）
    auto rollbackPlanId = generateId("rbplan");
    std::vector<domain::engineering::DeploymentStep> rollbackSteps;
    for (auto it = steps.rbegin(); it != steps.rend(); ++it) {
        domain::engineering::DeploymentStep rbStep;
        rbStep.stepId = "rb-" + it->stepId;
        rbStep.stepType = "rollback_package";
        rbStep.nodeId = it->nodeId;
        rbStep.instanceId = it->instanceId;
        rbStep.packageId = it->packageId;
        rbStep.targetPath = it->targetPath;
        rbStep.timeoutSec = it->timeoutSec;
        rollbackSteps.push_back(std::move(rbStep));
    }

    domain::engineering::DeploymentPlan plan;
    plan.planId = generateId("plan");
    plan.packageId = std::string(request.packageId);
    plan.packageVersion = pkg->packageVersion;
    plan.profileId = std::string(request.profileId);
    plan.targetRefs = request.targetRefs;
    plan.steps = std::move(steps);
    plan.rollbackPlanId = rollbackPlanId;
    plan.idempotencyKey = std::string(request.idempotencyKey);
    plan.status = "ready";
    plan.createdBy = std::string(request.requestedBy);
    plan.createdAt = now;
    plan.planHash = computePlanHash(plan);

    // 保存回滚计划
    domain::engineering::RollbackPlan rbPlan;
    rbPlan.rollbackPlanId = rollbackPlanId;
    rbPlan.planId = plan.planId;
    rbPlan.steps = std::move(rollbackSteps);
    rbPlan.createdAt = now;
    m_repository->saveRollbackPlan(rbPlan);

    m_repository->saveDeploymentPlan(plan);
    return plan;
}

domain::engineering::DeploymentValidationResult DeploymentServiceImpl::validateDeploymentPlan(
    std::string_view planId) const
{
    auto plan = m_repository->getDeploymentPlan(planId);
    if (!plan.has_value()) {
        domain::engineering::DeploymentValidationResult r;
        r.planId = std::string(planId);
        r.passed = false;
        r.summary = "plan not found";
        r.blockers.push_back({"blocker", "DEPLOYMENT_PLAN_NOT_FOUND", "plan not found", std::string(planId)});
        return r;
    }
    auto result = runValidation(*plan);

    // 缓存校验结果
    const_cast<DeploymentServiceImpl*>(this)->m_repository->saveValidationResult(
        std::string(planId), result);

    return result;
}

domain::engineering::DeploymentValidationResult DeploymentServiceImpl::runValidation(
    const domain::engineering::DeploymentPlan& plan) const
{
    domain::engineering::DeploymentValidationResult result;
    result.planId = plan.planId;
    result.passed = true;

    if (plan.packageId.empty()) {
        result.passed = false;
        result.blockers.push_back({"blocker", "DEPLOYMENT_PARAM_ERROR", "packageId is empty", plan.planId});
    }
    if (plan.profileId.empty()) {
        result.passed = false;
        result.blockers.push_back({"blocker", "DEPLOYMENT_PARAM_ERROR", "profileId is empty", plan.planId});
    }
    if (plan.steps.empty()) {
        result.passed = false;
        result.blockers.push_back({"blocker", "DEPLOYMENT_PARAM_ERROR", "no deployment steps", plan.planId});
    }
    if (plan.rollbackPlanId.empty()) {
        result.errors.push_back({"error", "DEPLOYMENT_PARAM_ERROR", "rollbackPlanId is empty", plan.planId});
    }
    if (plan.planHash.empty()) {
        result.warnings.push_back({"warning", "DEPLOYMENT_PARAM_ERROR", "planHash is empty", plan.planId});
    }

    result.summary = result.passed && result.blockers.empty() ? "passed" : "failed";
    if (result.blockers.empty() && !result.errors.empty()) result.summary = "passed_with_warnings";
    result.passed = result.blockers.empty();
    return result;
}

// ═══════════════════════════════════════════════════════════════════
//  ExecuteDeploymentPlan
// ═══════════════════════════════════════════════════════════════════

domain::engineering::DeploymentRecord DeploymentServiceImpl::executeDeploymentPlan(
    const domain::engineering::ExecuteDeploymentPlanRequest& request)
{
    requireNotEmpty(request.planId, "DEPLOYMENT_PARAM_ERROR: planId is empty");
    requireNotEmpty(request.m_operator, "DEPLOYMENT_PARAM_ERROR: operator is empty");

    auto plan = m_repository->getDeploymentPlan(request.planId);
    if (!plan.has_value())
        throw std::runtime_error("DEPLOYMENT_PLAN_NOT_FOUND: plan not found");

    if (plan->status != "ready")
        throw std::runtime_error("DEPLOYMENT_PLAN_CONFLICT: plan is not ready, current status=" + plan->status);

    const auto now = nowEpochSec();

    domain::engineering::DeploymentRecord record;
    record.deploymentId = generateId("deploy");
    record.planId = std::string(request.planId);
    record.packageId = plan->packageId;
    record.profileId = plan->profileId;
    record.status = "executing";
    record.m_operator = std::string(request.m_operator);
    record.startedAt = now;

    // 更新计划状态
    plan->status = "executing";
    m_repository->saveDeploymentPlan(*plan);

    // 创建 ServiceInstance 记录
    for (const auto& step : plan->steps) {
        domain::engineering::ServiceInstance inst;
        inst.instanceId = step.instanceId.empty() ? generateId("inst") : step.instanceId;
        inst.serviceName = "default";
        for (const auto& ref : plan->targetRefs) {
            if (ref.nodeId == step.nodeId && ref.instanceId == step.instanceId) {
                inst.serviceName = ref.serviceName;
                break;
            }
        }
        inst.nodeId = step.nodeId;
        inst.packageId = plan->packageId;
        inst.packageVersion = plan->packageVersion;
        inst.status = "planned";
        inst.lastDeploymentId = record.deploymentId;
        inst.profileId = plan->profileId;
        inst.updatedAt = now;
        m_repository->saveServiceInstance(inst);
    }

    // 执行步骤
    bool allSucceeded = true;
    for (const auto& step : plan->steps) {
        auto stepRecord = m_executor->executeStep(step);
        stepRecord.stepId = step.stepId;
        stepRecord.stepType = step.stepType;
        stepRecord.nodeId = step.nodeId;
        stepRecord.instanceId = step.instanceId;
        stepRecord.startedAt = now;
        stepRecord.finishedAt = nowEpochSec();
        record.stepRecords.push_back(stepRecord);

        if (stepRecord.status != "succeeded") {
            allSucceeded = false;
            record.errorCode = "DEPLOYMENT_EXECUTION_FAILED";
            record.message = "step " + step.stepId + " failed on node " + step.nodeId;
            // 更新实例状态为 failed
            updateInstanceFromStep(step, plan->packageId, plan->packageVersion,
                                    record.deploymentId, "failed");
            break;
        }
        // 更新实例状态为 deployed
        updateInstanceFromStep(step, plan->packageId, plan->packageVersion,
                                record.deploymentId, "deployed");
    }

    record.status = allSucceeded ? "succeeded" : "failed";
    record.finishedAt = nowEpochSec();

    // 更新计划状态
    plan->status = allSucceeded ? "succeeded" : "failed";
    m_repository->saveDeploymentPlan(*plan);

    m_repository->saveDeploymentRecord(record);
    return record;
}

// ═══════════════════════════════════════════════════════════════════
//  RollbackDeployment
// ═══════════════════════════════════════════════════════════════════

domain::engineering::RollbackRecord DeploymentServiceImpl::rollbackDeployment(
    const domain::engineering::RollbackDeploymentRequest& request)
{
    requireNotEmpty(request.deploymentId, "DEPLOYMENT_PARAM_ERROR: deploymentId is empty");
    requireNotEmpty(request.rollbackPlanId, "DEPLOYMENT_PARAM_ERROR: rollbackPlanId is empty");
    requireNotEmpty(request.m_operator, "DEPLOYMENT_PARAM_ERROR: operator is empty");
    requireNotEmpty(request.reason, "DEPLOYMENT_PARAM_ERROR: reason is empty");

    auto record = m_repository->getDeploymentRecord(request.deploymentId);
    if (!record.has_value())
        throw std::runtime_error("DEPLOYMENT_RECORD_NOT_FOUND: record not found");

    if (record->status != "failed" && record->status != "succeeded")
        throw std::runtime_error("DEPLOYMENT_ROLLBACK_NOT_AVAILABLE: deployment cannot be rolled back");

    auto rbPlan = m_repository->getRollbackPlan(request.rollbackPlanId);
    if (!rbPlan.has_value())
        throw std::runtime_error("DEPLOYMENT_ROLLBACK_FAILED: rollback plan not found");

    const auto now = nowEpochSec();

    domain::engineering::RollbackRecord rbRecord;
    rbRecord.rollbackId = generateId("rollback");
    rbRecord.deploymentId = std::string(request.deploymentId);
    rbRecord.rollbackPlanId = std::string(request.rollbackPlanId);
    rbRecord.status = "rolling_back";
    rbRecord.m_operator = std::string(request.m_operator);
    rbRecord.startedAt = now;

    // 更新原记录
    record->status = "rollback_required";
    m_repository->saveDeploymentRecord(*record);

    bool allSucceeded = true;
    for (const auto& step : rbPlan->steps) {
        auto stepRecord = m_executor->executeStep(step);
        stepRecord.stepId = step.stepId;
        stepRecord.stepType = step.stepType;
        stepRecord.nodeId = step.nodeId;
        stepRecord.instanceId = step.instanceId;
        stepRecord.startedAt = now;
        stepRecord.finishedAt = nowEpochSec();
        rbRecord.stepRecords.push_back(stepRecord);

        if (stepRecord.status != "succeeded") {
            allSucceeded = false;
            rbRecord.errorCode = "DEPLOYMENT_ROLLBACK_FAILED";
            rbRecord.message = "rollback step " + step.stepId + " failed on node " + step.nodeId;
            updateInstanceFromStep(step, "", "", record->deploymentId, "rollbacking");
            break;
        }
        updateInstanceFromStep(step, "", "", record->deploymentId, "rolled_back");
    }

    rbRecord.status = allSucceeded ? "rolled_back" : "failed";
    rbRecord.finishedAt = nowEpochSec();
    record->status = allSucceeded ? "rolled_back" : "rollback_required";
    m_repository->saveDeploymentRecord(*record);
    m_repository->saveRollbackRecord(rbRecord);
    return rbRecord;
}

// ═══════════════════════════════════════════════════════════════════
//  Query & Archive
// ═══════════════════════════════════════════════════════════════════

std::optional<domain::engineering::DeploymentRecord> DeploymentServiceImpl::getDeploymentRecord(
    std::string_view deploymentId) const
{
    return m_repository->getDeploymentRecord(deploymentId);
}

std::vector<domain::engineering::DeploymentRecord> DeploymentServiceImpl::listDeploymentRecords() const
{
    return m_repository->listDeploymentRecords();
}

domain::engineering::DeploymentStatus DeploymentServiceImpl::getDeploymentStatus(
    std::string_view deploymentId) const
{
    domain::engineering::DeploymentStatus status;
    auto record = m_repository->getDeploymentRecord(deploymentId);
    if (record.has_value()) {
        status.deploymentId = record->deploymentId;
        status.planId = record->planId;
        status.status = record->status;
        if (!record->stepRecords.empty())
            status.currentStepId = record->stepRecords.back().stepId;
        status.progress = record->stepRecords.empty() ? 0 : 100;
        status.updatedAt = record->finishedAt;
    } else {
        status.deploymentId = std::string(deploymentId);
        status.status = "not_found";
    }
    return status;
}

std::vector<domain::engineering::ServiceInstance> DeploymentServiceImpl::listServiceInstances(
    const domain::engineering::ListServiceInstancesRequest& request) const
{
    return m_repository->listServiceInstances(
        request.profileId, request.nodeId, request.serviceName, request.status);
}

domain::engineering::DeploymentArchiveResult DeploymentServiceImpl::archiveDeploymentRecord(
    std::string_view deploymentId,
    std::string_view archivedBy)
{
    requireNotEmpty(archivedBy, "DEPLOYMENT_PARAM_ERROR: archivedBy is empty");
    m_repository->archiveDeploymentRecord(deploymentId);
    domain::engineering::DeploymentArchiveResult result;
    result.deploymentId = std::string(deploymentId);
    result.success = true;
    result.archivedAt = nowEpochSec();
    return result;
}

// ═══════════════════════════════════════════════════════════════════
//  辅助
// ═══════════════════════════════════════════════════════════════════

void DeploymentServiceImpl::updateInstances(
    const std::vector<domain::engineering::DeploymentStep>& steps,
    const std::string& packageId, const std::string& packageVersion,
    const std::string& deploymentId, const std::string& newStatus)
{
    for (const auto& step : steps)
        updateInstanceFromStep(step, packageId, packageVersion, deploymentId, newStatus);
}

void DeploymentServiceImpl::updateInstanceFromStep(
    const domain::engineering::DeploymentStep& step,
    const std::string& packageId, const std::string& packageVersion,
    const std::string& deploymentId, const std::string& newStatus)
{
    if (step.instanceId.empty()) return;

    auto existing = m_repository->getServiceInstance(step.instanceId);
    domain::engineering::ServiceInstance inst;
    if (existing.has_value()) inst = *existing;
    else inst.instanceId = step.instanceId;

    if (!packageId.empty()) inst.packageId = packageId;
    if (!packageVersion.empty()) inst.packageVersion = packageVersion;
    inst.nodeId = step.nodeId;
    inst.status = newStatus;
    inst.lastDeploymentId = deploymentId;
    inst.updatedAt = nowEpochSec();
    m_repository->saveServiceInstance(inst);
}

}  // namespace huayan::service::engineeringdeployment
