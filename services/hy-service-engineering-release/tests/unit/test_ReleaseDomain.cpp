#include <huayan/domain/engineering/ReleaseModels.h>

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

    std::cout << "=== test_ReleaseDomain ===\n\n";

    {
        std::cout << "[Domain] ReleaseTicket\n";
        ReleaseTicket t;
        t.releaseId = "release-001";
        t.releaseName = "V1.2 发布";
        t.status = "draft";
        check(t.releaseId == "release-001", "releaseId");
        check(t.status == "draft", "status draft");
    }

    {
        std::cout << "\n[Domain] ReleaseWindow\n";
        ReleaseWindow w;
        w.windowId = "win-001";
        w.startAt = 1000;
        w.endAt = 2000;
        check(w.windowId == "win-001", "windowId");
        check(w.endAt - w.startAt == 1000, "duration");
    }

    {
        std::cout << "\n[Domain] ReleaseStrategy\n";
        ReleaseStrategy s;
        s.strategyType = "rolling";
        s.approvalRequired = true;
        s.rollbackRequired = true;
        check(s.strategyType == "rolling", "strategyType");
        check(s.approvalRequired, "approvalRequired");
    }

    {
        std::cout << "\n[Domain] ReleaseApproval\n";
        ReleaseApproval a;
        a.approvalId = "approval-001";
        a.releaseId = "release-001";
        a.decision = "approved";
        check(a.approvalId == "approval-001", "approvalId");
        check(a.decision == "approved", "decision");
    }

    {
        std::cout << "\n[Domain] ReleaseBatch\n";
        ReleaseBatch b;
        b.batchId = "batch-001";
        b.releaseId = "release-001";
        b.status = "ready";
        check(b.batchId == "batch-001", "batchId");
        check(b.status == "ready", "ready");
    }

    {
        std::cout << "\n[Domain] ReleaseExecution\n";
        ReleaseExecution e;
        e.executionId = "exec-001";
        e.status = "succeeded";
        check(e.executionId == "exec-001", "executionId");
        check(e.status == "succeeded", "succeeded");
    }

    {
        std::cout << "\n[Domain] ReleaseResult + Archive + Status\n";
        ReleaseResult r;
        r.releaseId = "release-001";
        r.status = "succeeded";
        r.summary = "ok";
        check(r.status == "succeeded", "succeeded");

        ReleaseArchiveRecord ar;
        ar.archiveId = "archive-001";
        ar.success = true;
        check(ar.success, "archive success");

        ReleaseStatus st;
        st.releaseId = "release-001";
        st.status = "released";
        st.progress = 100;
        check(st.progress == 100, "progress");
    }

    {
        std::cout << "\n[Domain] ReleaseValidationResult\n";
        ReleaseValidationResult vr;
        vr.passed = true;
        vr.summary = "ok";
        check(vr.passed, "passed");
        check(vr.summary == "ok", "summary");
    }

    {
        std::cout << "\n[Domain] 请求对象\n";
        CreateReleaseTicketRequest req;
        req.releaseName = "V1.2";
        req.packageId = "pkg-001";
        req.profileId = "profile-001";
        req.requestedBy = "tester";
        req.idempotencyKey = "key-001";
        check(!req.idempotencyKey.empty(), "CreateReleaseTicketRequest");

        ApproveReleaseTicketRequest areq;
        areq.releaseId = "release-001";
        areq.approver = "admin";
        check(!areq.approver.empty(), "ApproveReleaseTicketRequest");

        CreateReleaseBatchRequest breq;
        breq.releaseId = "release-001";
        breq.batchName = "批次1";
        check(!breq.batchName.empty(), "CreateReleaseBatchRequest");

        ExecuteReleaseBatchRequest ereq;
        ereq.batchId = "batch-001";
        ereq.m_operator = "tester";
        check(!ereq.batchId.empty(), "ExecuteReleaseBatchRequest");
    }

    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
