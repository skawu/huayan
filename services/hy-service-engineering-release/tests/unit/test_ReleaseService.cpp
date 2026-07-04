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

}  // namespace

int main()
{
    // ── Test 1: CreateReleaseTicket 成功 ────────────────
    {
        std::cout << "[Test 1] CreateReleaseTicket 成功\n";
        const auto root = makeTempRoot("t1");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");
        huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "V1.2 发布";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-001";
        req.targetRefs.push_back("node-001");

        auto ticket = svc.createReleaseTicket(req);
        check(!ticket.releaseId.empty(), "releaseId 非空");
        check(ticket.status == "draft", "初始状态 draft");
        check(ticket.releaseName == "V1.2 发布", "releaseName 一致");
        std::filesystem::remove_all(root);
    }

    // ── Test 2: SubmitReleaseTicket 成功 ────────────────
    {
        std::cout << "\n[Test 2] SubmitReleaseTicket 成功\n";
        const auto root = makeTempRoot("t2");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");
        huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "发布测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-submit";

        auto ticket = svc.createReleaseTicket(req);
        auto submitted = svc.submitReleaseTicket(ticket.releaseId, "tester");
        check(submitted.status == "pending_approval", "提交后状态 pending_approval");
        std::filesystem::remove_all(root);
    }

    // ── Test 3: ApproveReleaseTicket 成功 ────────────────
    {
        std::cout << "\n[Test 3] ApproveReleaseTicket 成功\n";
        const auto root = makeTempRoot("t3");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");
        huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "审批测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-approve";

        auto ticket = svc.createReleaseTicket(req);
        svc.submitReleaseTicket(ticket.releaseId, "tester");

        huayan::domain::engineering::ApproveReleaseTicketRequest areq;
        areq.releaseId = ticket.releaseId;
        areq.approver = "admin";
        auto approval = svc.approveReleaseTicket(areq);
        check(approval.decision == "approved", "审批通过");

        auto updated = svc.getReleaseTicket(ticket.releaseId);
        check(updated->status == "approved", "发布单状态 approved");
        std::filesystem::remove_all(root);
    }

    // ── Test 4: RejectReleaseTicket 成功 ────────────────
    {
        std::cout << "\n[Test 4] RejectReleaseTicket 成功\n";
        const auto root = makeTempRoot("t4");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");
        huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "驳回测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-reject";

        auto ticket = svc.createReleaseTicket(req);
        svc.submitReleaseTicket(ticket.releaseId, "tester");

        huayan::domain::engineering::ApproveReleaseTicketRequest areq;
        areq.releaseId = ticket.releaseId;
        areq.approver = "admin";
        areq.approvalComment = "方案不可行";
        auto approval = svc.rejectReleaseTicket(areq);
        check(approval.decision == "rejected", "审批驳回");
        check(approval.approvalComment == "方案不可行", "审批意见");

        auto updated = svc.getReleaseTicket(ticket.releaseId);
        check(updated->status == "rejected", "发布单状态 rejected");
        std::filesystem::remove_all(root);
    }

    // ── Test 5: CreateReleaseBatch 成功 ──────────────────
    {
        std::cout << "\n[Test 5] CreateReleaseBatch 成功\n";
        const auto root = makeTempRoot("t5");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");
        huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "批次测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-batch";

        auto ticket = svc.createReleaseTicket(req);
        svc.submitReleaseTicket(ticket.releaseId, "tester");
        huayan::domain::engineering::ApproveReleaseTicketRequest areq;
        areq.releaseId = ticket.releaseId;
        areq.approver = "admin";
        svc.approveReleaseTicket(areq);

        huayan::domain::engineering::CreateReleaseBatchRequest breq;
        breq.releaseId = ticket.releaseId;
        breq.batchName = "批次1";
        breq.operator_ = "tester";
        breq.targetRefs.push_back("node-001");

        auto batch = svc.createReleaseBatch(breq);
        check(!batch.batchId.empty(), "batchId 非空");
        check(batch.status == "ready", "批次状态 ready");
        check(batch.batchName == "批次1", "批次名称");

        auto ticket2 = svc.getReleaseTicket(ticket.releaseId);
        check(ticket2->status == "batching", "发布单状态 batching");
        std::filesystem::remove_all(root);
    }

    // ── Test 6: ExecuteReleaseBatch 成功 ────────────────
    {
        std::cout << "\n[Test 6] ExecuteReleaseBatch 成功\n";
        const auto root = makeTempRoot("t6");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");
        huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "执行测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-exec";

        auto ticket = svc.createReleaseTicket(req);
        svc.submitReleaseTicket(ticket.releaseId, "tester");
        huayan::domain::engineering::ApproveReleaseTicketRequest areq;
        areq.releaseId = ticket.releaseId;
        areq.approver = "admin";
        svc.approveReleaseTicket(areq);

        huayan::domain::engineering::CreateReleaseBatchRequest breq;
        breq.releaseId = ticket.releaseId;
        breq.batchName = "执行批次";
        breq.operator_ = "tester";
        auto batch = svc.createReleaseBatch(breq);

        huayan::domain::engineering::ExecuteReleaseBatchRequest exreq;
        exreq.batchId = batch.batchId;
        exreq.operator_ = "tester";
        auto execution = svc.executeReleaseBatch(exreq);
        check(execution.status == "succeeded", "执行状态 succeeded");
        check(!execution.executionId.empty(), "executionId 非空");

        std::optional<huayan::domain::engineering::ReleaseTicket> ticket2Opt = svc.getReleaseTicket(ticket.releaseId);
        check(ticket2Opt.has_value() && ticket2Opt->status == "released", "发布单状态 released");

        check(execution.releaseId == ticket.releaseId, "execution 绑定 ticket");
        check(execution.batchId == batch.batchId, "execution 绑定 batch");
        std::filesystem::remove_all(root);
    }

    // ── Test 7: CancelReleaseTicket 成功 ────────────────
    {
        std::cout << "\n[Test 7] CancelReleaseTicket 成功\n";
        const auto root = makeTempRoot("t7");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");
        huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "取消测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-cancel";

        auto ticket = svc.createReleaseTicket(req);
        auto cancelled = svc.cancelReleaseTicket(ticket.releaseId, "tester");
        check(cancelled.status == "cancelled", "取消后状态 cancelled");
        std::filesystem::remove_all(root);
    }

    // ── Test 8: ArchiveReleaseTicket 成功 ────────────────
    {
        std::cout << "\n[Test 8] ArchiveReleaseTicket 成功\n";
        const auto root = makeTempRoot("t8");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");
        huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "归档测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-archive";

        auto ticket = svc.createReleaseTicket(req);
        svc.submitReleaseTicket(ticket.releaseId, "tester");
        huayan::domain::engineering::ApproveReleaseTicketRequest areq;
        areq.releaseId = ticket.releaseId;
        areq.approver = "admin";
        svc.approveReleaseTicket(areq);

        huayan::domain::engineering::CreateReleaseBatchRequest breq;
        breq.releaseId = ticket.releaseId;
        breq.batchName = "归档批次";
        breq.operator_ = "tester";
        auto batch = svc.createReleaseBatch(breq);

        huayan::domain::engineering::ExecuteReleaseBatchRequest exreq;
        exreq.batchId = batch.batchId;
        exreq.operator_ = "tester";
        svc.executeReleaseBatch(exreq);

        auto archive = svc.archiveReleaseTicket(ticket.releaseId, "tester");
        check(archive.success == true, "归档成功");
        auto t2 = svc.getReleaseTicket(ticket.releaseId);
        check(t2->status == "archived", "发布单状态 archived");
        std::filesystem::remove_all(root);
    }

    // ── Test 9: 幂等创建 ──────────────────────────────────
    {
        std::cout << "\n[Test 9] 幂等创建\n";
        const auto root = makeTempRoot("t9");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");
        huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "幂等测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-same";

        auto t1 = svc.createReleaseTicket(req);
        auto t2 = svc.createReleaseTicket(req);
        check(t1.releaseId == t2.releaseId, "相同 idempotencyKey 返回相同 releaseId");
        std::filesystem::remove_all(root);
    }

    // ── Test 10: 重启恢复 ──────────────────────────────────
    {
        std::cout << "\n[Test 10] 重启恢复\n";
        const auto root = makeTempRoot("t10");
        std::string releaseId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
                root / "tickets", root / "batches", root / "executions");
            huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

            huayan::domain::engineering::CreateReleaseTicketRequest req;
            req.releaseName = "重启恢复测试";
            req.packageId = "pkg-001";
            req.profileId = "profile-001";
            req.requestedBy = "tester";
            req.idempotencyKey = "idem-restore";

            auto ticket = svc.createReleaseTicket(req);
            releaseId = ticket.releaseId;
        }
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
                root / "tickets", root / "batches", root / "executions");
            huayan::service::engineeringrelease::ReleaseServiceImpl svc2(std::move(repo2));
            auto restored = svc2.getReleaseTicket(releaseId);
            check(restored.has_value(), "重建后 ticket 存在");
            check(restored->releaseName == "重启恢复测试", "name 恢复");
            check(restored->status == "draft", "status 恢复");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 11: ID 路径逃逸拒绝 ──────────────────────────
    {
        std::cout << "\n[Test 11] ID 路径逃逸拒绝\n";
        const auto root = makeTempRoot("t11");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");

        bool caughtSlash = false;
        try { repo->getReleaseTicket("../escape"); }
        catch (const std::exception& ex) { caughtSlash = containsCode(ex.what(), "RELEASE_PARAM_ERROR"); }
        check(caughtSlash, "../escape ticket 被拒绝");

        bool caughtEmpty = false;
        try { repo->getReleaseBatch(""); }
        catch (const std::exception& ex) { caughtEmpty = containsCode(ex.what(), "RELEASE_PARAM_ERROR"); }
        check(caughtEmpty, "空 batchId 被拒绝");

        bool caughtAbs = false;
        try { repo->getReleaseExecution("/tmp/escape"); }
        catch (const std::exception& ex) { caughtAbs = containsCode(ex.what(), "RELEASE_PARAM_ERROR"); }
        check(caughtAbs, "/tmp/escape execution 被拒绝");

        bool caughtDotDot = false;
        try { repo->listBatchesByRelease("a/../b"); }
        catch (const std::exception& ex) { caughtDotDot = containsCode(ex.what(), "RELEASE_PARAM_ERROR"); }
        check(caughtDotDot, "a/../b 被拒绝");

        std::filesystem::remove_all(root);
    }

    // ── Test 12: getReleaseStatus ──────────────────────────
    {
        std::cout << "\n[Test 12] getReleaseStatus\n";
        const auto root = makeTempRoot("t12");
        auto repo = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            root / "tickets", root / "batches", root / "executions");
        huayan::service::engineeringrelease::ReleaseServiceImpl svc(std::move(repo));

        auto st = svc.getReleaseStatus("nonexistent");
        check(st.status == "not_found", "不存在返回 not_found");

        huayan::domain::engineering::CreateReleaseTicketRequest req;
        req.releaseName = "状态测试";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-status";
        auto ticket = svc.createReleaseTicket(req);

        auto st2 = svc.getReleaseStatus(ticket.releaseId);
        check(st2.status == "draft", "draft 状态");
        std::filesystem::remove_all(root);
    }

    // ── 统计 ──────────────────────────────────────────────
    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
