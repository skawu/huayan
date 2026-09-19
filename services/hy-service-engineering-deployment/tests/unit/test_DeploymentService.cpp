#include "DeploymentServiceImpl.h"

#include <huayan/infrastructure/engineering/DeploymentRepository.h>

#include <chrono>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#ifdef _WIN32
#include <process.h>
#define HUAYAN_GETPID _getpid
#else
#include <unistd.h>
#define HUAYAN_GETPID getpid
#endif

namespace {

int testCount = 0;
int passCount = 0;

void check(bool condition, const char* name)
{
    ++testCount;
    if (condition) { ++passCount; std::cout << "  ✓ " << name << '\n'; }
    else { std::cout << "  ✗ " << name << '\n'; }
}

bool containsCode(const std::string& msg, const std::string& code)
{
    return msg.find(code) != std::string::npos;
}

void safeRemoveAll(const std::filesystem::path& p)
{
    std::error_code ec;
    std::filesystem::remove_all(p, ec);  // best-effort：忽略文件锁/权限导致的偶发失败
}

std::filesystem::path makeTempRoot(const char* suffix)
{
    // 优先使用项目内临时根（避开系统 Temp 被杀软实时扫描导致的偶发卡顿/锁冲突）；
    // 可通过环境变量 HUAYAN_TEST_TMP 覆盖，否则退回当前工作目录下的 .deploy_test_tmp，
    // 最后才退回系统 temp_directory_path()。
    std::filesystem::path base;
    if (const char* env = std::getenv("HUAYAN_TEST_TMP")) {
        base = env;
    } else {
        base = std::filesystem::current_path() / ".deploy_test_tmp";
    }
    const auto stamp = std::to_string(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
    auto root = base / (std::string("t_") + stamp + "_" + std::to_string(HUAYAN_GETPID()) + "_" + suffix);
    std::error_code ec;
    std::filesystem::create_directories(root, ec);
    return root;
}

// ── Mock Package Client ─────────────────────────────────

struct MockPackageClient : public huayan::application::engineering::IPackageServiceClient {
    std::optional<huayan::domain::engineering::RuntimePackage> storedPackage;
    huayan::domain::engineering::PackageValidationResult storedValidation;
    bool throwOnGet{false};

    std::optional<huayan::domain::engineering::RuntimePackage> getRuntimePackage(
        std::string_view) const override {
        if (throwOnGet) return std::nullopt;
        return storedPackage;
    }

    huayan::domain::engineering::PackageValidationResult validateRuntimePackage(
        std::string_view) const override {
        return storedValidation;
    }
};

// ── Mock Executor ───────────────────────────────────────

struct MockExecutor : public huayan::application::engineering::IDeploymentExecutor {
    bool failOnStep{false};
    std::string failStepId;

    huayan::domain::engineering::DeploymentStepRecord executeStep(
        const huayan::domain::engineering::DeploymentStep& step) const override {
        huayan::domain::engineering::DeploymentStepRecord r;
        if (failOnStep && step.stepId == failStepId) {
            r.status = "failed";
            r.errorCode = "DEPLOYMENT_EXECUTION_FAILED";
            r.message = "mock step failure";
        } else {
            r.status = "succeeded";
        }
        return r;
    }
};

}  // namespace

void addDirectories(huayan::domain::engineering::CreateDeploymentProfileRequest& req)
{
    req.directories.runtimeRoot = "/opt/huayan/runtime";
    req.directories.packageRoot = "/userdata/huayan/packages";
    req.directories.logRoot = "/var/log/huayan";
    req.directories.tempRoot = "/tmp/huayan";
    req.ports.servicePortRange = "8000-9000";
    req.ports.adminPortRange = "9001-9010";
    req.resourceLimits.maxMemoryMb = "4096";
    req.resourceLimits.maxCpu = "4";
}

int main()
{
    // 强制 stdout 无缓冲：本测试在 Windows + 重定向 + 链接 Qt 的环境下，
    // 进程正常退出时 std::cout 缓冲偶发不被刷新，导致 ctest 捕获为空输出而判失败。
    std::cout << std::unitbuf;
    using huayan::domain::engineering::DeploymentNode;
    using huayan::domain::engineering::DeploymentTargetRef;

    // ── Test 1: CreateDeploymentProfile 成功 ────────────────
    {
        std::cout << "[Test 1] CreateDeploymentProfile 成功\n";
        const auto root = makeTempRoot("t1");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest req;
        req.profileName = "产线 A";
        req.createdBy = "tester";
        req.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        req.serviceInstances.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(req);

        auto profile = svc.createDeploymentProfile(req);
        check(!profile.profileId.empty(), "profileId 非空");
        check(profile.profileName == "产线 A", "profileName 一致");
        check(profile.nodes.size() == 1, "有 1 个节点");
        check(profile.directories.runtimeRoot == "/opt/huayan/runtime", "directories.runtimeRoot 已保存");
        check(profile.ports.servicePortRange == "8000-9000", "ports 已保存");
        check(profile.resourceLimits.maxMemoryMb == "4096", "resourceLimits 已保存");
        safeRemoveAll(root);
    }

    // ── Test 2: GetDeploymentProfile 成功 ────────────────────
    {
        std::cout << "\n[Test 2] GetDeploymentProfile 成功\n";
        const auto root = makeTempRoot("t2");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest req;
        req.profileName = "产线 B";
        req.createdBy = "tester";
        addDirectories(req);
        auto created = svc.createDeploymentProfile(req);
        auto got = svc.getDeploymentProfile(created.profileId);
        check(got.has_value(), "get 成功");
        check(got->profileName == "产线 B", "名称一致");
        check(got->directories.runtimeRoot == "/opt/huayan/runtime", "directories 持久化");
        check(got->resourceLimits.maxMemoryMb == "4096", "resourceLimits 持久化");
        safeRemoveAll(root);
    }

    // ── Test 3: ListDeploymentProfiles 成功 ──────────────────
    {
        std::cout << "\n[Test 3] ListDeploymentProfiles\n";
        const auto root = makeTempRoot("t3");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest req;
        req.profileName = "Profile-1";
        req.createdBy = "tester";
        addDirectories(req);
        svc.createDeploymentProfile(req);
        req.profileName = "Profile-2";
        addDirectories(req);
        svc.createDeploymentProfile(req);
        auto list = svc.listDeploymentProfiles();
        check(list.size() >= 2, "至少有 2 个 profile");
        safeRemoveAll(root);
    }

    // ── Test 4: CreateDeploymentPlan 成功 ────────────────────
    {
        std::cout << "\n[Test 4] CreateDeploymentPlan 成功\n";
        const auto root = makeTempRoot("t4");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->packageId = "pkg-001";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedPackage->status = "built";
        pkgClient->storedValidation.passed = true;
        pkgClient->storedValidation.summary = "passed";

        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "部署配置";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest planReq;
        planReq.packageId = "pkg-001";
        planReq.profileId = profile.profileId;
        planReq.requestedBy = "tester";
        planReq.idempotencyKey = "idem-001";
        planReq.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});

        auto plan = svc.createDeploymentPlan(planReq);
        check(!plan.planId.empty(), "planId 非空");
        check(plan.status == "ready", "计划状态 ready");
        check(!plan.planHash.empty(), "planHash 非空");
        check(!plan.rollbackPlanId.empty(), "rollbackPlanId 非空");
        check(plan.steps.size() == 1, "有 1 个步骤");
        safeRemoveAll(root);
    }

    // ── Test 5: RuntimePackage 不存在 ────────────────────────
    {
        std::cout << "\n[Test 5] RuntimePackage 不存在\n";
        const auto root = makeTempRoot("t5");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->throwOnGet = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "nonexistent";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        bool caught = false;
        try { svc.createDeploymentPlan(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "DEPLOYMENT_PACKAGE_NOT_FOUND"); }
        check(caught, "抛出 DEPLOYMENT_PACKAGE_NOT_FOUND");
        safeRemoveAll(root);
    }

    // ── Test 6: 发布包校验失败 ────────────────────────────────
    {
        std::cout << "\n[Test 6] RuntimePackage 校验失败\n";
        const auto root = makeTempRoot("t6");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedValidation.passed = false;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-invalid";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        bool caught = false;
        try { svc.createDeploymentPlan(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "DEPLOYMENT_PACKAGE_INVALID"); }
        check(caught, "抛出 DEPLOYMENT_PACKAGE_INVALID");
        safeRemoveAll(root);
    }

    // ── Test 7: 发布包状态不可部署 ────────────────────────────
    {
        std::cout << "\n[Test 7] 发布包状态不可部署\n";
        const auto root = makeTempRoot("t7");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "archived"; // 不可部署
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-archived";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        bool caught = false;
        try { svc.createDeploymentPlan(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "DEPLOYMENT_PACKAGE_STATUS_INVALID"); }
        check(caught, "抛出 DEPLOYMENT_PACKAGE_STATUS_INVALID");
        safeRemoveAll(root);
    }

    // ── Test 8: 部署配置不存在 ────────────────────────────────
    {
        std::cout << "\n[Test 8] 部署配置不存在\n";
        const auto root = makeTempRoot("t8");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = "nonexistent-profile";
        req.requestedBy = "tester";
        bool caught = false;
        try { svc.createDeploymentPlan(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "DEPLOYMENT_PROFILE_NOT_FOUND"); }
        check(caught, "抛出 DEPLOYMENT_PROFILE_NOT_FOUND");
        safeRemoveAll(root);
    }

    // ── Test 9: 目标节点不存在 ────────────────────────────────
    {
        std::cout << "\n[Test 9] 目标节点不存在\n";
        const auto root = makeTempRoot("t9");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "测试配置";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.targetRefs.push_back({"target-001", "nonexistent-node", "", "", ""});
        bool caught = false;
        try { svc.createDeploymentPlan(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "DEPLOYMENT_NODE_NOT_FOUND"); }
        check(caught, "抛出 DEPLOYMENT_NODE_NOT_FOUND");
        safeRemoveAll(root);
    }

    // ── Test 10: 目标实例不存在 ───────────────────────────────
    {
        std::cout << "\n[Test 10] 目标实例非法\n";
        const auto root = makeTempRoot("t10");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "测试配置";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        // 不添加 serviceInstances，但引用一个
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.targetRefs.push_back({"target-001", "node-001", "nonexistent-inst", "hy-runtime", ""});
        bool caught = false;
        try { svc.createDeploymentPlan(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "DEPLOYMENT_TARGET_INVALID"); }
        check(caught, "抛出 DEPLOYMENT_TARGET_INVALID");
        safeRemoveAll(root);
    }

    // ── Test 11: 幂等性 ───────────────────────────────────────
    {
        std::cout << "\n[Test 11] 幂等创建计划\n";
        const auto root = makeTempRoot("t11");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "幂等测试";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-plan";
        req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
        auto plan1 = svc.createDeploymentPlan(req);
        auto plan2 = svc.createDeploymentPlan(req);
        check(plan1.planId == plan2.planId, "相同 idempotencyKey 返回相同 planId");
        safeRemoveAll(root);
    }

    // ── Test 12: planHash 稳定性 ──────────────────────────────
    {
        std::cout << "\n[Test 12] planHash 稳定性\n";
        const auto root = makeTempRoot("t12");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = " hash测试";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-hash";
        req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
        auto plan1 = svc.createDeploymentPlan(req);
        check(!plan1.planHash.empty(), "planHash 非空");
        // 相同内容重复创建（不同 idempotencyKey）应为不同 planId 但相同 planHash
        req.idempotencyKey = "idem-hash-2";
        auto plan2 = svc.createDeploymentPlan(req);
        check(plan1.planHash == plan2.planHash, "相同内容 planHash 一致");
        safeRemoveAll(root);
    }

    // ── Test 13: 持久化 + 重启恢复 ────────────────────────────
    {
        std::cout << "\n[Test 13] 持久化：重建可恢复 Plan\n";
        const auto root = makeTempRoot("t13");
        std::string planId;
        std::string rbPlanId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
                root / "profiles", root / "plans", root / "records", root / "instances");
            auto pkgClient = std::make_unique<MockPackageClient>();
            pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
            pkgClient->storedPackage->status = "built";
            pkgClient->storedPackage->packageVersion = "1.0.0";
            pkgClient->storedValidation.passed = true;
            auto exec = std::make_unique<MockExecutor>();
            huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
                std::move(repo), std::move(pkgClient), std::move(exec));

            huayan::domain::engineering::CreateDeploymentProfileRequest preq;
            preq.profileName = "持久化测试";
            preq.createdBy = "tester";
            preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
            preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(preq);
            auto profile = svc.createDeploymentProfile(preq);

            huayan::domain::engineering::CreateDeploymentPlanRequest req;
            req.packageId = "pkg-001";
            req.profileId = profile.profileId;
            req.requestedBy = "tester";
            req.idempotencyKey = "idem-persist";
            req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
            auto plan = svc.createDeploymentPlan(req);
            planId = plan.planId;
            rbPlanId = plan.rollbackPlanId;
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
                root / "profiles", root / "plans", root / "records", root / "instances");
            // 直接通过仓储重建验证持久化
            auto plan2 = repo2->getDeploymentPlan(planId);
            check(plan2.has_value(), "重建后可读取 Plan");
            check(plan2->rollbackPlanId == rbPlanId, "rollbackPlanId 恢复");
            check(plan2->status == "ready", "status 恢复");
            check(!plan2->planHash.empty(), "planHash 恢复");
        }
        safeRemoveAll(root);
    }

    // ── Test 14: RollbackPlan 持久化 ──────────────────────────
    {
        std::cout << "\n[Test 14] RollbackPlan 持久化\n";
        const auto root = makeTempRoot("t14");
        std::string rbPlanId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
                root / "profiles", root / "plans", root / "records", root / "instances");
            auto pkgClient = std::make_unique<MockPackageClient>();
            pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
            pkgClient->storedPackage->status = "built";
            pkgClient->storedPackage->packageVersion = "1.0.0";
            pkgClient->storedValidation.passed = true;
            auto exec = std::make_unique<MockExecutor>();
            huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
                std::move(repo), std::move(pkgClient), std::move(exec));

            huayan::domain::engineering::CreateDeploymentProfileRequest preq;
            preq.profileName = "rb持久化";
            preq.createdBy = "tester";
            preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
            preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(preq);
            auto profile = svc.createDeploymentProfile(preq);

            huayan::domain::engineering::CreateDeploymentPlanRequest req;
            req.packageId = "pkg-001";
            req.profileId = profile.profileId;
            req.requestedBy = "tester";
            req.idempotencyKey = "idem-rb";
            req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
            auto plan = svc.createDeploymentPlan(req);
            rbPlanId = plan.rollbackPlanId;
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
                root / "profiles", root / "plans", root / "records", root / "instances");
            auto rb2 = repo2->getRollbackPlan(rbPlanId);
            check(rb2.has_value(), "重建后可读取 RollbackPlan");
            check(rb2->steps.size() == 1, "rollback steps 恢复");
        }
        safeRemoveAll(root);
    }

    // ── Test 15: ValidateDeploymentPlan ───────────────────────
    {
        std::cout << "\n[Test 15] ValidateDeploymentPlan\n";
        const auto root = makeTempRoot("t15");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "校验测试";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-val";
        req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
        auto plan = svc.createDeploymentPlan(req);
        auto result = svc.validateDeploymentPlan(plan.planId);
        check(result.passed == true, "校验通过");
        check(!result.summary.empty(), "有摘要");
        // 不存在的计划
        auto r2 = svc.validateDeploymentPlan("nonexistent");
        check(r2.passed == false, "不存在的 plan 校验失败");
        safeRemoveAll(root);
    }

    // ── Test 16: ExecuteDeploymentPlan 成功 ───────────────────
    {
        std::cout << "\n[Test 16] ExecuteDeploymentPlan 成功\n";
        const auto root = makeTempRoot("t16");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "执行测试";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-exec";
        req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
        auto plan = svc.createDeploymentPlan(req);

        huayan::domain::engineering::ExecuteDeploymentPlanRequest execReq;
        execReq.planId = plan.planId;
        execReq.m_operator = "tester";
        auto record = svc.executeDeploymentPlan(execReq);
        check(record.status == "succeeded", "DeploymentRecord 状态为 succeeded");
        check(!record.deploymentId.empty(), "deploymentId 非空");
        check(record.stepRecords.size() == 1, "有步骤记录");
        check(record.stepRecords[0].status == "succeeded", "步骤成功");
        // 验证 ServiceInstance 更新
        auto instances = svc.listServiceInstances({});
        check(instances.size() >= 1, "有 ServiceInstance");
        if (!instances.empty()) check(instances[0].status == "deployed", "实例状态为 deployed");
        safeRemoveAll(root);
    }

    // ── Test 17: ExecuteDeploymentPlan 失败 ───────────────────
    {
        std::cout << "\n[Test 17] ExecuteDeploymentPlan 失败\n";
        const auto root = makeTempRoot("t17");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        exec->failOnStep = true;
        exec->failStepId = "step-1";
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "失败测试";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-fail";
        req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
        auto plan = svc.createDeploymentPlan(req);

        huayan::domain::engineering::ExecuteDeploymentPlanRequest execReq;
        execReq.planId = plan.planId;
        execReq.m_operator = "tester";
        auto record = svc.executeDeploymentPlan(execReq);
        check(record.status == "failed", "DeploymentRecord 状态为 failed");
        check(!record.errorCode.empty(), "有 errorCode");
        safeRemoveAll(root);
    }

    // ── Test 18: RollbackDeployment 成功 ──────────────────────
    {
        std::cout << "\n[Test 18] RollbackDeployment 成功\n";
        const auto root = makeTempRoot("t18");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "回滚测试";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-rollback";
        req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
        auto plan = svc.createDeploymentPlan(req);

        huayan::domain::engineering::ExecuteDeploymentPlanRequest execReq;
        execReq.planId = plan.planId;
        execReq.m_operator = "tester";
        auto record = svc.executeDeploymentPlan(execReq);

        huayan::domain::engineering::RollbackDeploymentRequest rbReq;
        rbReq.deploymentId = record.deploymentId;
        rbReq.rollbackPlanId = plan.rollbackPlanId;
        rbReq.m_operator = "tester";
        rbReq.reason = "回滚测试";
        auto rbRecord = svc.rollbackDeployment(rbReq);
        check(rbRecord.status == "rolled_back", "RollbackRecord 状态为 rolled_back");
        check(!rbRecord.rollbackId.empty(), "rollbackId 非空");
        safeRemoveAll(root);
    }

    // ── Test 19: ListServiceInstances 过滤 ────────────────────
    {
        std::cout << "\n[Test 19] ListServiceInstances 过滤\n";
        const auto root = makeTempRoot("t19");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "过滤测试";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-A", "节点 A", "runtime", "2.0", "linux", "ready"});
        preq.nodes.push_back({"node-B", "节点 B", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"inst-A", "node-A", "svc1", "hy-runtime", "primary"});
        preq.serviceInstances.push_back({"inst-B", "node-B", "svc2", "hy-runtime", "standby"});
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-filter";
        req.targetRefs.push_back({"target-001", "node-A", "svc1", "svc1", "primary"});
        req.targetRefs.push_back({"target-002", "node-B", "svc2", "svc2", "standby"});
        auto plan = svc.createDeploymentPlan(req);

        huayan::domain::engineering::ExecuteDeploymentPlanRequest execReq;
        execReq.planId = plan.planId;
        execReq.m_operator = "tester";
        svc.executeDeploymentPlan(execReq);

        // 按 nodeId 过滤
        huayan::domain::engineering::ListServiceInstancesRequest filter;
        filter.nodeId = "node-A";
        auto byNode = svc.listServiceInstances(filter);
        check(!byNode.empty(), "按 nodeId 过滤有结果");
        if (!byNode.empty()) check(byNode[0].nodeId == "node-A", "结果 nodeId 正确");

        // 按 serviceName 过滤
        filter = {}; filter.serviceName = "svc2";
        auto bySvc = svc.listServiceInstances(filter);
        check(!bySvc.empty(), "按 serviceName 过滤有结果");

        // 按 status 过滤
        filter = {}; filter.status = "deployed";
        auto byStatus = svc.listServiceInstances(filter);
        check(!byStatus.empty(), "按 status 过滤有结果");
        safeRemoveAll(root);
    }

    // ── Test 20: ArchiveDeploymentRecord ──────────────────────
    {
        std::cout << "\n[Test 20] ArchiveDeploymentRecord\n";
        const auto root = makeTempRoot("t20");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "归档测试";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);
        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-archive";
        req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
        auto plan = svc.createDeploymentPlan(req);
        huayan::domain::engineering::ExecuteDeploymentPlanRequest execReq;
        execReq.planId = plan.planId;
        execReq.m_operator = "tester";
        auto record = svc.executeDeploymentPlan(execReq);
        auto ar = svc.archiveDeploymentRecord(record.deploymentId, "tester");
        check(ar.success == true, "归档成功");
        auto archived = svc.getDeploymentRecord(record.deploymentId);
        check(archived.has_value() && archived->status == "archived", "记录状态为 archived");
        safeRemoveAll(root);
    }

    // ── Test 21: getDeploymentStatus ──────────────────────────
    {
        std::cout << "\n[Test 21] getDeploymentStatus\n";
        const auto root = makeTempRoot("t21");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        auto ds = svc.getDeploymentStatus("nonexistent");
        check(ds.status == "not_found", "不存在的 deployment 返回 not_found");
        safeRemoveAll(root);
    }

    // ── Test 22: targetRefs 为空拒绝 ──────────────────────────
    {
        std::cout << "\n[Test 22] targetRefs 为空拒绝\n";
        const auto root = makeTempRoot("t22");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "空目标测试";
        preq.createdBy = "tester";
        addDirectories(preq);
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        bool caught = false;
        try { svc.createDeploymentPlan(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "DEPLOYMENT_TARGET_INVALID"); }
        check(caught, "空 targetRefs 抛出 DEPLOYMENT_TARGET_INVALID");
        safeRemoveAll(root);
    }

    // ── Test 23: 目录策略缺失拒绝 ─────────────────────────────
    {
        std::cout << "\n[Test 23] 目录策略缺失拒绝\n";
        const auto root = makeTempRoot("t23");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "缺失目录";
        preq.createdBy = "tester";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-nodir";
        req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
        bool caught = false;
        try { svc.createDeploymentPlan(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "DEPLOYMENT_PROFILE_INVALID"); }
        check(caught, "目录缺失抛出 DEPLOYMENT_PROFILE_INVALID");
        safeRemoveAll(root);
    }

    // ── Test 24: targetPath 来自 profile.directories ──────────
    {
        std::cout << "\n[Test 24] targetPath 来自 profile.directories\n";
        const auto root = makeTempRoot("t24");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");
        auto pkgClient = std::make_unique<MockPackageClient>();
        pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkgClient->storedPackage->status = "built";
        pkgClient->storedPackage->packageVersion = "1.0.0";
        pkgClient->storedValidation.passed = true;
        auto exec = std::make_unique<MockExecutor>();
        huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
            std::move(repo), std::move(pkgClient), std::move(exec));

        huayan::domain::engineering::CreateDeploymentProfileRequest preq;
        preq.profileName = "路径测试";
        preq.createdBy = "tester";
        preq.directories.packageRoot = "/custom/packages";
        preq.directories.logRoot = "/var/log";
        preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
        preq.serviceInstances.push_back({"inst-001", "node-001", "my-service", "hy-runtime", "primary"});
        auto profile = svc.createDeploymentProfile(preq);

        huayan::domain::engineering::CreateDeploymentPlanRequest req;
        req.packageId = "pkg-001";
        req.profileId = profile.profileId;
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-path";
        req.targetRefs.push_back({"target-001", "node-001", "my-service", "my-service", "primary"});
        auto plan = svc.createDeploymentPlan(req);
        check(plan.steps.size() == 1, "有 1 个步骤");
        check(!plan.steps[0].targetPath.empty(), "targetPath 非空");
        check(plan.steps[0].targetPath.find("/custom/packages/") == 0, "targetPath 以 packageRoot 开头");
        check(plan.steps[0].targetPath.find("my-service") != std::string::npos, "targetPath 包含 serviceName");
        safeRemoveAll(root);
    }

    // ── Test 25: ID 路径逃逸拒绝 ──────────────────────────
    {
        std::cout << "\n[Test 25] ID 路径逃逸拒绝\n";
        const auto root = makeTempRoot("t25");
        auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            root / "profiles", root / "plans", root / "records", root / "instances");

        // 直接通过仓储验证 ID 校验
        bool caughtSlash = false;
        try { repo->getDeploymentProfile("../escape"); }
        catch (const std::exception& ex) { caughtSlash = containsCode(ex.what(), "DEPLOYMENT_PARAM_ERROR"); }
        check(caughtSlash, "../../escape profile 被拒绝");

        bool caughtDotDot = false;
        try { repo->getDeploymentPlan("a/b"); }
        catch (const std::exception& ex) { caughtDotDot = containsCode(ex.what(), "DEPLOYMENT_PARAM_ERROR"); }
        check(caughtDotDot, "a/b plan 被拒绝");

        bool caughtBackslash = false;
        try { repo->getServiceInstance("a\\b"); }
        catch (const std::exception& ex) { caughtBackslash = containsCode(ex.what(), "DEPLOYMENT_PARAM_ERROR"); }
        check(caughtBackslash, "a\\b instance 被拒绝");

        bool caughtAbs = false;
        try { repo->getDeploymentRecord("/tmp/escape"); }
        catch (const std::exception& ex) { caughtAbs = containsCode(ex.what(), "DEPLOYMENT_PARAM_ERROR"); }
        check(caughtAbs, "/tmp/escape record 被拒绝");

        bool caughtEmpty = false;
        try { repo->getDeploymentProfile(""); }
        catch (const std::exception& ex) { caughtEmpty = containsCode(ex.what(), "DEPLOYMENT_PARAM_ERROR"); }
        check(caughtEmpty, "空 profileId 被拒绝");

        safeRemoveAll(root);
    }

    // ── Test 26: stepRecords 重启恢复 ──────────────────────
    {
        std::cout << "\n[Test 26] stepRecords 重启恢复\n";
        const auto root = makeTempRoot("t26");
        std::string deployId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
                root / "profiles", root / "plans", root / "records", root / "instances");
            auto pkgClient = std::make_unique<MockPackageClient>();
            pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
            pkgClient->storedPackage->status = "built";
            pkgClient->storedPackage->packageVersion = "1.0.0";
            pkgClient->storedValidation.passed = true;
            auto exec = std::make_unique<MockExecutor>();
            huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
                std::move(repo), std::move(pkgClient), std::move(exec));

            huayan::domain::engineering::CreateDeploymentProfileRequest preq;
            preq.profileName = "stepRecords恢复";
            preq.createdBy = "tester";
            preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
            preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
            addDirectories(preq);
            auto profile = svc.createDeploymentProfile(preq);

            huayan::domain::engineering::CreateDeploymentPlanRequest req;
            req.packageId = "pkg-001";
            req.profileId = profile.profileId;
            req.requestedBy = "tester";
            req.idempotencyKey = "idem-sr";
            req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
            auto plan = svc.createDeploymentPlan(req);

            huayan::domain::engineering::ExecuteDeploymentPlanRequest execReq;
            execReq.planId = plan.planId;
            execReq.m_operator = "tester";
            auto record = svc.executeDeploymentPlan(execReq);
            deployId = record.deploymentId;
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
                root / "profiles", root / "plans", root / "records", root / "instances");
            auto loaded = repo2->getDeploymentRecord(deployId);
            check(loaded.has_value(), "重建后 record 存在");
            check(!loaded->stepRecords.empty(), "重建后 stepRecords 不为空");
            check(loaded->stepRecords[0].status == "succeeded", "步骤状态恢复正确");
            check(loaded->stepRecords[0].stepId == "step-1", "步骤 ID 恢复");
        }
        safeRemoveAll(root);
    }

    // ── Test 27: deploymentStatus 重启后 state 正常 ────────
    {
        std::cout << "\n[Test 27] deploymentStatus 重启后正常\n";
        const auto root = makeTempRoot("t27");
        std::string deployId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
                root / "profiles", root / "plans", root / "records", root / "instances");
            auto pkgClient = std::make_unique<MockPackageClient>();
            pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
            pkgClient->storedPackage->status = "built";
            pkgClient->storedPackage->packageVersion = "1.0.0";
            pkgClient->storedValidation.passed = true;
            auto exec = std::make_unique<MockExecutor>();
            huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
                std::move(repo), std::move(pkgClient), std::move(exec));

            huayan::domain::engineering::CreateDeploymentProfileRequest preq;
            preq.profileName = "重启状态测试";
            preq.createdBy = "tester";
            preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
            preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
            addDirectories(preq);
            auto profile = svc.createDeploymentProfile(preq);

            huayan::domain::engineering::CreateDeploymentPlanRequest req;
            req.packageId = "pkg-001";
            req.profileId = profile.profileId;
            req.requestedBy = "tester";
            req.idempotencyKey = "idem-ds";
            req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
            auto plan = svc.createDeploymentPlan(req);

            huayan::domain::engineering::ExecuteDeploymentPlanRequest execReq;
            execReq.planId = plan.planId;
            execReq.m_operator = "tester";
            auto record = svc.executeDeploymentPlan(execReq);
            deployId = record.deploymentId;
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
                root / "profiles", root / "plans", root / "records", root / "instances");
            auto pkgClient2 = std::make_unique<MockPackageClient>();
            auto exec2 = std::make_unique<MockExecutor>();
            huayan::service::engineeringdeployment::DeploymentServiceImpl svc2(
                std::move(repo2), std::move(pkgClient2), std::move(exec2));
            // getDeploymentStatus 通过仓储间接读取 stepRecords
            auto ds = svc2.getDeploymentStatus(deployId);
            check(ds.status == "succeeded", "重启后状态 succeeded");
            check(!ds.currentStepId.empty(), "重启后有 currentStepId");
            check(ds.progress == 100, "重启后 progress 正确");
        }
        safeRemoveAll(root);
    }

    // ── Test 28: ValidationResult 持久化 ────────────────────
    {
        std::cout << "\n[Test 28] ValidationResult 持久化\n";
        const auto root = makeTempRoot("t28");
        std::string planId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
                root / "profiles", root / "plans", root / "records", root / "instances");
            auto pkgClient = std::make_unique<MockPackageClient>();
            pkgClient->storedPackage = huayan::domain::engineering::RuntimePackage{};
            pkgClient->storedPackage->status = "built";
            pkgClient->storedPackage->packageVersion = "1.0.0";
            pkgClient->storedValidation.passed = true;
            auto exec = std::make_unique<MockExecutor>();
            huayan::service::engineeringdeployment::DeploymentServiceImpl svc(
                std::move(repo), std::move(pkgClient), std::move(exec));

            huayan::domain::engineering::CreateDeploymentProfileRequest preq;
            preq.profileName = "校验持久化";
            preq.createdBy = "tester";
            preq.nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});
            preq.serviceInstances.push_back({"inst-001", "node-001", "svc", "hy-runtime", "primary"});
            addDirectories(preq);
            auto profile = svc.createDeploymentProfile(preq);

            huayan::domain::engineering::CreateDeploymentPlanRequest req;
            req.packageId = "pkg-001";
            req.profileId = profile.profileId;
            req.requestedBy = "tester";
            req.idempotencyKey = "idem-valpersist";
            req.targetRefs.push_back({"target-001", "node-001", "svc", "hy-runtime", "primary"});
            auto plan = svc.createDeploymentPlan(req);
            planId = plan.planId;
            svc.validateDeploymentPlan(planId);
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
                root / "profiles", root / "plans", root / "records", root / "instances");
            auto vr = repo2->getValidationResult(planId);
            check(vr.has_value(), "重建后 validation 存在");
            check(vr->passed == true, "重建后 passed=true");
            check(!vr->summary.empty(), "重建后有 summary");
        }
        safeRemoveAll(root);
    }

    // ── 统计 ──────────────────────────────────────────────────
    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";

    // 整体清理项目内临时根（best-effort）
    if (const char* env = std::getenv("HUAYAN_TEST_TMP")) {
        safeRemoveAll(env);
    } else {
        safeRemoveAll(std::filesystem::current_path() / ".deploy_test_tmp");
    }
    return (passCount == testCount) ? 0 : 1;
}
