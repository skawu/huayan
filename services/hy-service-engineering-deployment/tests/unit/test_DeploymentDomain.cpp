#include <huayan/domain/engineering/DeploymentModels.h>

#include <iostream>

namespace {

int testCount = 0;
int passCount = 0;

void check(bool condition, const char* name)
{
    ++testCount;
    if (condition) { ++passCount; std::cout << "  ✓ " << name << '\n'; }
    else { std::cout << "  ✗ " << name << '\n'; }
}

}  // namespace

int main()
{
    using namespace huayan::domain::engineering;

    std::cout << "=== test_DeploymentDomain ===\n\n";

    {
        std::cout << "[Domain] DeploymentNode\n";
        DeploymentNode n;
        n.nodeId = "node-001";
        n.nodeName = "运行时节点 1";
        n.nodeType = "runtime";
        n.runtimeVersion = "2.0.0";
        n.platform = "windows";
        n.status = "ready";
        check(n.nodeId == "node-001", "nodeId");
        check(n.status == "ready", "status");
    }

    {
        std::cout << "\n[Domain] DeploymentProfile\n";
        DeploymentProfile p;
        p.profileId = "profile-001";
        p.profileName = "产线 A";
        p.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        p.serviceInstances.push_back({"target-001", "node-001", "inst-001", "hy-runtime", "primary"});
        p.directories.runtimeRoot = "/opt/huayan/runtime";
        p.directories.logRoot = "/var/log/huayan";
        p.ports.servicePortRange = "8000-9000";
        p.resourceLimits.maxMemoryMb = "4096";
        check(p.profileId == "profile-001", "profileId");
        check(p.nodes.size() == 1, "nodes 大小");
        check(p.serviceInstances.size() == 1, "serviceInstances 大小");
        check(p.directories.runtimeRoot == "/opt/huayan/runtime", "directories.runtimeRoot");
        check(p.ports.servicePortRange == "8000-9000", "ports");
        check(p.resourceLimits.maxMemoryMb == "4096", "resourceLimits");
    }

    {
        std::cout << "\n[Domain] DeploymentTargetRef\n";
        DeploymentTargetRef r;
        r.targetId = "target-001";
        r.nodeId = "node-001";
        r.instanceId = "inst-001";
        r.serviceName = "hy-runtime";
        r.role = "primary";
        check(r.targetId == "target-001", "targetId");
    }

    {
        std::cout << "\n[Domain] DeploymentStep\n";
        DeploymentStep s;
        s.stepId = "step-001";
        s.stepType = "deploy_package";
        s.nodeId = "node-001";
        s.timeoutSec = 300;
        check(s.stepId == "step-001", "stepId");
        check(s.timeoutSec == 300, "timeoutSec");
    }

    {
        std::cout << "\n[Domain] DeploymentPlan\n";
        DeploymentPlan plan;
        plan.planId = "plan-001";
        plan.packageId = "pkg-001";
        plan.status = "ready";
        plan.planHash = "abc123";
        check(plan.status == "ready", "status ready");
        check(plan.planHash == "abc123", "planHash");
    }

    {
        std::cout << "\n[Domain] RollbackPlan\n";
        RollbackPlan rb;
        rb.rollbackPlanId = "rb-001";
        rb.planId = "plan-001";
        rb.steps.push_back({"rb-step-1", "rollback_package", "node-001", "inst-001", "", "", 300, {}});
        check(rb.rollbackPlanId == "rb-001", "rollbackPlanId");
        check(rb.steps.size() == 1, "steps");
    }

    {
        std::cout << "\n[Domain] DeploymentRecord\n";
        DeploymentRecord r;
        r.deploymentId = "deploy-001";
        r.status = "succeeded";
        r.stepRecords.push_back({"step-1", "deploy", "node-1", "inst-1", "succeeded", "", "", 1000, 1005});
        check(r.deploymentId == "deploy-001", "deploymentId");
        check(r.status == "succeeded", "status");
        check(r.stepRecords.size() == 1, "stepRecords");
    }

    {
        std::cout << "\n[Domain] DeploymentStepRecord\n";
        DeploymentStepRecord sr;
        sr.stepId = "step-001";
        sr.status = "succeeded";
        sr.errorCode = "";
        sr.startedAt = 1000;
        sr.finishedAt = 1005;
        check(sr.status == "succeeded", "succeeded");
        check(sr.finishedAt - sr.startedAt == 5, "duration");
    }

    {
        std::cout << "\n[Domain] RollbackRecord\n";
        RollbackRecord rr;
        rr.rollbackId = "rollback-001";
        rr.status = "rolled_back";
        check(rr.rollbackId == "rollback-001", "rollbackId");
        check(rr.status == "rolled_back", "rolled_back");
    }

    {
        std::cout << "\n[Domain] ServiceInstance\n";
        ServiceInstance inst;
        inst.instanceId = "inst-001";
        inst.serviceName = "hy-runtime";
        inst.status = "deployed";
        inst.lastDeploymentId = "deploy-001";
        inst.profileId = "profile-001";
        check(inst.instanceId == "inst-001", "instanceId");
        check(inst.status == "deployed", "deployed");
        check(inst.profileId == "profile-001", "profileId");
    }

    {
        std::cout << "\n[Domain] DeploymentValidationResult\n";
        DeploymentValidationResult r;
        r.planId = "plan-001";
        r.passed = true;
        r.summary = "passed";
        r.blockers.push_back({"blocker", "E-001", "err", "plan-001"});
        r.passed = false;
        check(r.passed == false, "可设为 false");
        check(r.blockers.size() == 1, "blockers");
        check(r.blockers[0].code == "E-001", "code");
    }

    {
        std::cout << "\n[Domain] DeploymentStatus + ArchiveResult\n";
        DeploymentStatus ds;
        ds.deploymentId = "deploy-001";
        ds.status = "succeeded";
        ds.progress = 100;
        check(ds.progress == 100, "progress");
        DeploymentArchiveResult ar;
        ar.deploymentId = "deploy-001";
        ar.success = true;
        check(ar.success, "archive success");
    }

    {
        std::cout << "\n[Domain] 请求对象\n";
        CreateDeploymentProfileRequest cpr;
        cpr.profileName = "产线 A";
        cpr.createdBy = "tester";
        check(!cpr.profileName.empty(), "CreateDeploymentProfileRequest");

        CreateDeploymentPlanRequest cplr;
        cplr.packageId = "pkg-001";
        cplr.profileId = "profile-001";
        cplr.idempotencyKey = "key-001";
        check(!cplr.idempotencyKey.empty(), "CreateDeploymentPlanRequest idempotencyKey");

        ExecuteDeploymentPlanRequest edpr;
        edpr.planId = "plan-001";
        edpr.m_operator = "tester";
        check(!edpr.planId.empty(), "ExecuteDeploymentPlanRequest");

        RollbackDeploymentRequest rdr;
        rdr.deploymentId = "deploy-001";
        rdr.m_operator = "tester";
        check(!rdr.deploymentId.empty(), "RollbackDeploymentRequest");
    }

    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
