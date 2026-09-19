#include "ReleaseServiceImpl.h"

#include <huayan/infrastructure/engineering/ReleaseRepository.h>

#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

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

std::filesystem::path makeTempRoot(const char* suffix)
{
    auto root = std::filesystem::temp_directory_path()
        / (std::string("huayan_release_test_") + suffix);
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}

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

struct MockDeploymentClient : public huayan::application::engineering::IDeploymentServiceClient {
    std::optional<huayan::domain::engineering::DeploymentProfile> storedProfile;
    huayan::domain::engineering::DeploymentPlan storedPlan;
    huayan::domain::engineering::DeploymentRecord storedRecord;
    bool failPlan{false};
    bool failExecute{false};

    std::optional<huayan::domain::engineering::DeploymentProfile> getDeploymentProfile(
        std::string_view) const override { return storedProfile; }

    huayan::domain::engineering::DeploymentPlan createDeploymentPlan(
        std::string_view, std::string_view,
        const std::vector<huayan::domain::engineering::DeploymentTargetRef>&,
        std::string_view) const override {
        if (failPlan) throw std::runtime_error("plan failed");
        return storedPlan;
    }

    huayan::domain::engineering::DeploymentRecord executeDeploymentPlan(
        std::string_view, std::string_view,
        std::string_view) const override {
        return storedRecord;
    }

    std::optional<huayan::domain::engineering::DeploymentRecord> getDeploymentRecord(
        std::string_view) const override { return std::nullopt; }
};

auto makeRepo(const std::filesystem::path& root) {
    return std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
        root / "tickets", root / "batches", root / "executions", root / "archives", root / "approvals");
}

auto makeSvc(std::unique_ptr<huayan::infrastructure::engineering::ReleaseRepository> repo) {
    auto pkgClient = std::make_unique<MockPackageClient>();
    auto deployClient = std::make_unique<MockDeploymentClient>();
    auto pkgPtr = pkgClient.get();
    auto depPtr = deployClient.get();
    huayan::service::engineeringrelease::ReleaseServiceImpl* svcPtr = nullptr;
    auto svc = std::make_unique<huayan::service::engineeringrelease::ReleaseServiceImpl>(
        std::move(repo), std::move(pkgClient), std::move(deployClient));
    return std::make_tuple(std::move(svc), pkgPtr, depPtr);
}

auto makeApprovedTicket(huayan::service::engineeringrelease::ReleaseServiceImpl& svc,
                         const std::string& idemKey)
{
    huayan::domain::engineering::CreateReleaseTicketRequest req;
    req.releaseName = "测试发布";
    req.packageId = "pkg-001";
    req.profileId = "profile-001";
    req.requestedBy = "tester";
    req.idempotencyKey = idemKey;
    req.targetRefs.push_back("node-001");
    auto ticket = svc.createReleaseTicket(req);
    svc.submitReleaseTicket(ticket.releaseId, "tester");
    huayan::domain::engineering::ApproveReleaseTicketRequest areq;
    areq.releaseId = ticket.releaseId;
    areq.approver = "admin";
    svc.approveReleaseTicket(areq);
    return ticket;
}

}  // namespace

int main()
{
    // ── Test 1: CreateReleaseTicket 成功 ────────────────
    {
        std::cout << "[Test 1] CreateReleaseTicket 成功\n";
        const auto root = makeTempRoot("t1");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedPackage->packageVersion = "2.1.0";
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "节点1", "runtime", "2.0", "linux", "ready"});

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "V1.2 发布";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-001";
        req.targetRefs.push_back("node-001");

        auto ticket = svc->createReleaseTicket(req);
        check(!ticket.releaseId.empty(), "releaseId 非空");
        check(ticket.status == "draft", "初始状态 draft");
        check(ticket.packageVersion == "2.1.0", "packageVersion 来自 RuntimePackage");
        check(ticket.releaseName == "V1.2 发布", "releaseName 一致");
        std::filesystem::remove_all(root);
    }

    // ── Test 2: SubmitReleaseTicket 成功 ────────────────
    {
        std::cout << "\n[Test 2] SubmitReleaseTicket 成功\n";
        const auto root = makeTempRoot("t2");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "发布测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-submit";
        req.targetRefs.push_back("node-001");

        auto ticket = svc->createReleaseTicket(req);
        auto submitted = svc->submitReleaseTicket(ticket.releaseId, "tester");
        check(submitted.status == "pending_approval", "提交后状态 pending_approval");
        std::filesystem::remove_all(root);
    }

    // ── Test 3: ApproveReleaseTicket 成功 ────────────────
    {
        std::cout << "\n[Test 3] ApproveReleaseTicket 成功\n";
        const auto root = makeTempRoot("t3");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "审批测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-approve";
        req.targetRefs.push_back("node-001");

        auto ticket = svc->createReleaseTicket(req);
        svc->submitReleaseTicket(ticket.releaseId, "tester");

        huayan::domain::engineering::ApproveReleaseTicketRequest areq;
        areq.releaseId = ticket.releaseId;
        areq.approver = "admin";
        auto approval = svc->approveReleaseTicket(areq);
        check(approval.decision == "approved", "审批通过");

        auto updated = svc->getReleaseTicket(ticket.releaseId);
        check(updated->status == "approved", "发布单状态 approved");
        std::filesystem::remove_all(root);
    }

    // ── Test 4: RejectReleaseTicket 成功 ────────────────
    {
        std::cout << "\n[Test 4] RejectReleaseTicket 成功\n";
        const auto root = makeTempRoot("t4");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "驳回测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-reject";
        req.targetRefs.push_back("node-001");

        auto ticket = svc->createReleaseTicket(req);
        svc->submitReleaseTicket(ticket.releaseId, "tester");

        huayan::domain::engineering::ApproveReleaseTicketRequest areq;
        areq.releaseId = ticket.releaseId;
        areq.approver = "admin";
        areq.approvalComment = "方案不可行";
        auto approval = svc->rejectReleaseTicket(areq);
        check(approval.decision == "rejected", "审批驳回");
        check(approval.approvalComment == "方案不可行", "审批意见");

        auto updated = svc->getReleaseTicket(ticket.releaseId);
        check(updated->status == "rejected", "发布单状态 rejected");
        std::filesystem::remove_all(root);
    }

    // ── Test 5: CreateReleaseBatch 成功 ──────────────────
    {
        std::cout << "\n[Test 5] CreateReleaseBatch 成功\n";
        const auto root = makeTempRoot("t5");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});
        dep->storedPlan.planId = "plan-from-client";

        auto ticket = makeApprovedTicket(*svc, "idem-batch");

        huayan::domain::engineering::CreateReleaseBatchRequest breq;
        breq.releaseId = ticket.releaseId;
        breq.batchName = "批次1";
        breq.m_operator = "tester";
        breq.targetRefs.push_back("node-001");

        auto batch = svc->createReleaseBatch(breq);
        check(!batch.batchId.empty(), "batchId 非空");
        check(batch.status == "ready", "批次状态 ready");
        check(batch.deploymentPlanId == "plan-from-client", "deploymentPlanId 来自 client");

        auto ticket2 = svc->getReleaseTicket(ticket.releaseId);
        check(ticket2->status == "batching", "发布单状态 batching");
        std::filesystem::remove_all(root);
    }

    // ── Test 6: ExecuteReleaseBatch 成功 ────────────────
    {
        std::cout << "\n[Test 6] ExecuteReleaseBatch 成功\n";
        const auto root = makeTempRoot("t6");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});
        dep->storedPlan.planId = "plan-001";
        dep->storedRecord.deploymentId = "deploy-001";
        dep->storedRecord.status = "succeeded";

        auto ticket = makeApprovedTicket(*svc, "idem-exec");

        huayan::domain::engineering::CreateReleaseBatchRequest breq;
        breq.releaseId = ticket.releaseId;
        breq.batchName = "执行批次";
        breq.m_operator = "tester";
        breq.targetRefs.push_back("node-001");
        auto batch = svc->createReleaseBatch(breq);

        huayan::domain::engineering::ExecuteReleaseBatchRequest exreq;
        exreq.batchId = batch.batchId;
        exreq.m_operator = "tester";
        auto execution = svc->executeReleaseBatch(exreq);
        check(execution.status == "succeeded", "执行状态 succeeded");
        check(execution.deploymentId == "deploy-001", "deploymentId 来自 client");

        auto ticket2 = svc->getReleaseTicket(ticket.releaseId);
        check(ticket2->status == "released", "发布单状态 released");
        std::filesystem::remove_all(root);
    }

    // ── Test 7: ExecuteReleaseBatch 失败 ────────────────
    {
        std::cout << "\n[Test 7] ExecuteReleaseBatch 失败\n";
        const auto root = makeTempRoot("t7");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});
        dep->storedPlan.planId = "plan-fail";
        dep->storedRecord.deploymentId = "deploy-fail";
        dep->storedRecord.status = "failed";

        auto ticket = makeApprovedTicket(*svc, "idem-execfail");

        huayan::domain::engineering::CreateReleaseBatchRequest breq;
        breq.releaseId = ticket.releaseId;
        breq.batchName = "失败批次";
        breq.m_operator = "tester";
        breq.targetRefs.push_back("node-001");
        auto batch = svc->createReleaseBatch(breq);

        huayan::domain::engineering::ExecuteReleaseBatchRequest exreq;
        exreq.batchId = batch.batchId;
        exreq.m_operator = "tester";
        auto execution = svc->executeReleaseBatch(exreq);
        check(execution.status == "failed", "执行状态 failed");
        check(!execution.errorCode.empty(), "有 errorCode");
        check(execution.deploymentId == "deploy-fail", "deploymentId 来自 client");

        auto ticket2 = svc->getReleaseTicket(ticket.releaseId);
        check(ticket2->status == "failed", "发布单状态 failed");
        std::filesystem::remove_all(root);
    }

    // ── Test 8: CancelReleaseTicket 成功 ────────────────
    {
        std::cout << "\n[Test 8] CancelReleaseTicket 成功\n";
        const auto root = makeTempRoot("t8");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "取消测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-cancel";
        req.targetRefs.push_back("node-001");

        auto ticket = svc->createReleaseTicket(req);
        auto cancelled = svc->cancelReleaseTicket(ticket.releaseId, "tester");
        check(cancelled.status == "cancelled", "取消后状态 cancelled");
        std::filesystem::remove_all(root);
    }

    // ── Test 9: ArchiveReleaseTicket 成功 ────────────────
    {
        std::cout << "\n[Test 9] ArchiveReleaseTicket 成功\n";
        const auto root = makeTempRoot("t9");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});
        dep->storedPlan.planId = "plan-arc";
        dep->storedRecord.deploymentId = "deploy-arc";
        dep->storedRecord.status = "succeeded";

        auto ticket = makeApprovedTicket(*svc, "idem-archive");
        huayan::domain::engineering::CreateReleaseBatchRequest breq;
        breq.releaseId = ticket.releaseId;
        breq.batchName = "归档批次";
        breq.m_operator = "tester";
        breq.targetRefs.push_back("node-001");
        auto batch = svc->createReleaseBatch(breq);
        huayan::domain::engineering::ExecuteReleaseBatchRequest exreq;
        exreq.batchId = batch.batchId;
        exreq.m_operator = "tester";
        svc->executeReleaseBatch(exreq);
        auto archive = svc->archiveReleaseTicket(ticket.releaseId, "tester");
        check(archive.success == true, "归档成功");
        auto t2 = svc->getReleaseTicket(ticket.releaseId);
        check(t2->status == "archived", "发布单状态 archived");
        std::filesystem::remove_all(root);
    }

    // ── Test 10: 幂等创建 ──────────────────────────────────
    {
        std::cout << "\n[Test 10] 幂等创建\n";
        const auto root = makeTempRoot("t10");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "幂等测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-same";
        req.targetRefs.push_back("node-001");

        auto t1 = svc->createReleaseTicket(req);
        auto t2 = svc->createReleaseTicket(req);
        check(t1.releaseId == t2.releaseId, "相同 idempotencyKey 返回相同 releaseId");
        std::filesystem::remove_all(root);
    }

    // ── Test 11: 重启恢复 ──────────────────────────────────
    {
        std::cout << "\n[Test 11] 重启恢复\n";
        const auto root = makeTempRoot("t11");
        std::string releaseId;
        {
            auto [svc, pkg, dep] = makeSvc(makeRepo(root));
            pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
            pkg->storedValidation.passed = true;
            dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
            dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});

            huayan::domain::engineering::CreateReleaseTicketRequest req;
            req.releaseName = "重启恢复测试";
            req.packageId = "pkg-001";
            req.profileId = "profile-001";
            req.requestedBy = "tester";
            req.idempotencyKey = "idem-restore";
            req.targetRefs.push_back("node-001");

            auto ticket = svc->createReleaseTicket(req);
            releaseId = ticket.releaseId;
        }
        {
            auto repo2 = makeRepo(root);
            huayan::service::engineeringrelease::ReleaseServiceImpl svc2(
                std::move(repo2),
                std::make_unique<MockPackageClient>(),
                std::make_unique<MockDeploymentClient>());
            auto restored = svc2.getReleaseTicket(releaseId);
            check(restored.has_value(), "重建后 ticket 存在");
            check(restored->releaseName == "重启恢复测试", "name 恢复");
            check(restored->status == "draft", "status 恢复");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 12: ID 路径逃逸拒绝 ──────────────────────────
    {
        std::cout << "\n[Test 12] ID 路径逃逸拒绝\n";
        const auto root = makeTempRoot("t12");
        auto repo = makeRepo(root);

        bool caughtSlash = false;
        try { repo->getReleaseTicket("../escape"); }
        catch (const std::exception& ex) { caughtSlash = containsCode(ex.what(), "RELEASE_PARAM_ERROR"); }
        check(caughtSlash, "../escape ticket 被拒绝");

        bool caughtEmpty = false;
        try { repo->getReleaseBatch(""); }
        catch (const std::exception& ex) { caughtEmpty = containsCode(ex.what(), "RELEASE_PARAM_ERROR"); }
        check(caughtEmpty, "空 batchId 被拒绝");

        std::filesystem::remove_all(root);
    }

    // ── Test 13: getReleaseStatus ──────────────────────────
    {
        std::cout << "\n[Test 13] getReleaseStatus\n";
        const auto root = makeTempRoot("t13");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});

        auto st = svc->getReleaseStatus("nonexistent");
        check(st.status == "not_found", "不存在返回 not_found");

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "状态测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-status";
        req.targetRefs.push_back("node-001");
        auto ticket = svc->createReleaseTicket(req);

        auto st2 = svc->getReleaseStatus(ticket.releaseId);
        check(st2.status == "draft", "draft 状态");
        std::filesystem::remove_all(root);
    }

    // ── Test 14: targetRefs 为空拒绝 ──────────────────────
    {
        std::cout << "\n[Test 14] targetRefs 为空拒绝\n";
        const auto root = makeTempRoot("t14");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "空目标";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-target";

        bool caught = false;
        try { svc->createReleaseTicket(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "RELEASE_TARGET_INVALID"); }
        check(caught, "空 targetRefs 抛出 RELEASE_TARGET_INVALID");
        std::filesystem::remove_all(root);
    }

    // ── Test 15: idempotencyKey 为空拒绝 ──────────────────
    {
        std::cout << "\n[Test 15] idempotencyKey 为空拒绝\n";
        const auto root = makeTempRoot("t15");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "无幂等键";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.targetRefs.push_back("node-001");

        bool caught = false;
        try { svc->createReleaseTicket(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "RELEASE_PARAM_ERROR"); }
        check(caught, "空 idempotencyKey 抛出 RELEASE_PARAM_ERROR");
        std::filesystem::remove_all(root);
    }

    // ── Test 16: package 不存在 ──────────────────────────
    {
        std::cout << "\n[Test 16] package 不存在\n";
        const auto root = makeTempRoot("t16");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->throwOnGet = true;

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "包不存在";
        req.packageId = "nonexistent";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-pkgmissing";
        req.targetRefs.push_back("node-001");

        bool caught = false;
        try { svc->createReleaseTicket(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "RELEASE_PACKAGE_NOT_FOUND"); }
        check(caught, "抛 RELEASE_PACKAGE_NOT_FOUND");
        std::filesystem::remove_all(root);
    }

    // ── Test 17: package 校验失败 ──────────────────────────
    {
        std::cout << "\n[Test 17] package 校验失败\n";
        const auto root = makeTempRoot("t17");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = false;

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "校验失败";
        req.packageId = "pkg-invalid";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-pkginvalid";
        req.targetRefs.push_back("node-001");

        bool caught = false;
        try { svc->createReleaseTicket(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "RELEASE_PACKAGE_INVALID"); }
        check(caught, "抛 RELEASE_PACKAGE_INVALID");
        std::filesystem::remove_all(root);
    }

    // ── Test 18: profile 不存在 ──────────────────────────
    {
        std::cout << "\n[Test 18] profile 不存在\n";
        const auto root = makeTempRoot("t18");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = std::nullopt; // profile not found

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "无配置";
        req.packageId = "pkg-001";
        req.profileId = "nonexistent";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-promissing";
        req.targetRefs.push_back("node-001");

        bool caught = false;
        try { svc->createReleaseTicket(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "RELEASE_PROFILE_NOT_FOUND"); }
        check(caught, "抛 RELEASE_PROFILE_NOT_FOUND");
        std::filesystem::remove_all(root);
    }

    // ── Test 19: releaseWindow 非法 ──────────────────────
    {
        std::cout << "\n[Test 19] releaseWindow 非法\n";
        const auto root = makeTempRoot("t19");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "窗口测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-window";
        req.targetRefs.push_back("node-001");
        req.releaseWindow.windowId = "win-001";
        req.releaseWindow.startAt = 200;
        req.releaseWindow.endAt = 100; // end before start

        bool caught = false;
        try { svc->createReleaseTicket(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "RELEASE_WINDOW_INVALID"); }
        check(caught, "结束早于开始抛 RELEASE_WINDOW_INVALID");
        std::filesystem::remove_all(root);
    }

    // ── Test 20: ReleaseResult 重启恢复 ──────────────────
    {
        std::cout << "\n[Test 20] ReleaseResult 重启恢复\n";
        const auto root = makeTempRoot("t20");
        std::string releaseId;
        {
            auto [svc, pkg, dep] = makeSvc(makeRepo(root));
            pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
            pkg->storedValidation.passed = true;
            dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
            dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});
            dep->storedPlan.planId = "plan-res";
            dep->storedRecord.deploymentId = "deploy-res";
            dep->storedRecord.status = "succeeded";

            auto ticket = makeApprovedTicket(*svc, "idem-resultpersist");
            releaseId = ticket.releaseId;
            huayan::domain::engineering::CreateReleaseBatchRequest breq;
            breq.releaseId = ticket.releaseId;
            breq.batchName = "结果批次";
            breq.m_operator = "tester";
            breq.targetRefs.push_back("node-001");
            auto batch = svc->createReleaseBatch(breq);
            huayan::domain::engineering::ExecuteReleaseBatchRequest exreq;
            exreq.batchId = batch.batchId;
            exreq.m_operator = "tester";
            svc->executeReleaseBatch(exreq);
        }
        {
            auto repo2 = makeRepo(root);
            auto result = repo2->getReleaseResult(releaseId);
            check(result.has_value(), "重建后 ReleaseResult 存在");
            check(result->status == "succeeded", "状态恢复");
            check(!result->batchResults.empty(), "batchResults 不为空");
            check(result->batchResults[0].status == "succeeded", "batch 状态恢复");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 21: ReleaseArchiveRecord 重启恢复 ────────────
    {
        std::cout << "\n[Test 21] ReleaseArchiveRecord 重启恢复\n";
        const auto root = makeTempRoot("t21");
        std::string archiveId;
        {
            auto [svc, pkg, dep] = makeSvc(makeRepo(root));
            pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
            pkg->storedValidation.passed = true;
            dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
            dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});
            dep->storedPlan.planId = "plan-arcpersist";
            dep->storedRecord.deploymentId = "deploy-arcpersist";
            dep->storedRecord.status = "succeeded";

            auto ticket = makeApprovedTicket(*svc, "idem-arcpersist");
            huayan::domain::engineering::CreateReleaseBatchRequest breq;
            breq.releaseId = ticket.releaseId;
            breq.batchName = "归档批次";
            breq.m_operator = "tester";
            breq.targetRefs.push_back("node-001");
            auto batch = svc->createReleaseBatch(breq);
            huayan::domain::engineering::ExecuteReleaseBatchRequest exreq;
            exreq.batchId = batch.batchId;
            exreq.m_operator = "tester";
            svc->executeReleaseBatch(exreq);
            auto archive = svc->archiveReleaseTicket(ticket.releaseId, "tester");
            archiveId = archive.archiveId;
        }
        {
            auto repo2 = makeRepo(root);
            auto rec = repo2->getReleaseArchiveRecord(archiveId);
            check(rec.has_value(), "重建后归档记录存在");
            check(rec->success == true, "success 恢复");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 22: CreateReleaseBatch targetRefs 为空拒绝 ────
    {
        std::cout << "\n[Test 22] CreateReleaseBatch targetRefs 为空拒绝\n";
        const auto root = makeTempRoot("t22");
        auto [svc, pkg, dep] = makeSvc(makeRepo(root));
        pkg->storedPackage = huayan::domain::engineering::RuntimePackage{};
        pkg->storedValidation.passed = true;
        dep->storedProfile = huayan::domain::engineering::DeploymentProfile{};
        dep->storedProfile->nodes.push_back({"node-001", "", "", "", ""});

        auto ticket = makeApprovedTicket(*svc, "idem-batchempty");

        huayan::domain::engineering::CreateReleaseBatchRequest breq;
        breq.releaseId = ticket.releaseId;
        breq.batchName = "空批次";
        breq.m_operator = "tester";

        bool caught = false;
        try { svc->createReleaseBatch(breq); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "RELEASE_TARGET_INVALID"); }
        check(caught, "空 targetRefs 抛 RELEASE_TARGET_INVALID");
        std::filesystem::remove_all(root);
    }

    // ── 统计 ──────────────────────────────────────────────
    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
