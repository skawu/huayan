#include <huayan/domain/governance/VersionModels.h>

#include <iostream>

namespace {

int testCount = 0;
int passCount = 0;

void check(bool condition, const char* name) {
    ++testCount;
    if (condition) { ++passCount; std::cout << "  ✓ " << name << '\n'; }
    else { std::cout << "  ✗ " << name << '\n'; }
}

}  // namespace

int main() {
    using namespace huayan::domain::governance;

    std::cout << "=== test_VersionDomain ===\n\n";

    {
        std::cout << "[Domain] VersionRecord\n";
        VersionRecord r;
        r.versionId = "ver-001";
        r.componentType = "service";
        r.componentName = "hy-runtime";
        r.status = "registered";
        check(r.versionId == "ver-001", "versionId");
        check(r.status == "registered", "status");
    }

    {
        std::cout << "\n[Domain] VersionRef\n";
        VersionRef ref;
        ref.componentType = "service";
        ref.componentName = "hy-runtime";
        ref.version = "1.0.0";
        check(ref.version == "1.0.0", "version");
    }

    {
        std::cout << "\n[Domain] VersionConstraint\n";
        VersionConstraint c;
        c.constraintId = "constraint-001";
        c.componentName = "hy-runtime";
        c.minVersion = "1.0.0";
        c.maxVersion = "3.0.0";
        check(c.constraintId == "constraint-001", "constraintId");
        check(c.minVersion == "1.0.0", "minVersion");
    }

    {
        std::cout << "\n[Domain] CompatibilityRule\n";
        CompatibilityRule r;
        r.ruleId = "rule-001";
        r.level = "compatible";
        r.status = "active";
        check(r.ruleId == "rule-001", "ruleId");
        check(r.level == "compatible", "compatible");
    }

    {
        std::cout << "\n[Domain] CompatibilityMatrix\n";
        CompatibilityMatrix m;
        m.matrixId = "matrix-001";
        m.scenario = "release";
        check(m.matrixId == "matrix-001", "matrixId");
    }

    {
        std::cout << "\n[Domain] CompatibilityResult\n";
        CompatibilityResult r;
        r.checkId = "check-001";
        r.passed = true;
        r.level = "compatible";
        r.checkedAt = 1000;
        check(r.checkId == "check-001", "checkId");
        check(r.passed, "passed");
        check(r.level == "compatible", "level");
    }

    {
        std::cout << "\n[Domain] UpgradeConstraintResult\n";
        UpgradeConstraintResult r;
        r.checkId = "upgrade-001";
        r.passed = true;
        r.summary = "upgrade_allowed";
        check(r.passed, "passed");
    }

    {
        std::cout << "\n[Domain] AuditRecord + ArchiveRecord\n";
        VersionAuditRecord a;
        a.auditId = "audit-001";
        a.action = "register";
        check(a.action == "register", "audit action");

        VersionArchiveRecord ar;
        ar.archiveId = "archive-001";
        ar.success = true;
        check(ar.success, "archive success");
    }

    {
        std::cout << "\n[Domain] 请求对象\n";
        RegisterVersionRequest rvr;
        rvr.componentType = "service";
        rvr.componentName = "hy-runtime";
        rvr.version = "1.0.0";
        rvr.idempotencyKey = "key-001";
        check(!rvr.idempotencyKey.empty(), "RegisterVersionRequest");

        CheckCompatibilityRequest ccr;
        ccr.sourceRef.componentType = "service";
        ccr.targetRef.componentType = "service";
        ccr.scenario = "release";
        check(!ccr.scenario.empty(), "CheckCompatibilityRequest");

        CheckUpgradeConstraintRequest ucr;
        ucr.componentName = "hy-runtime";
        ucr.currentVersion = "1.0.0";
        ucr.targetVersion = "2.0.0";
        check(!ucr.targetVersion.empty(), "CheckUpgradeConstraintRequest");

        ArchiveVersionRecordRequest avr;
        avr.versionId = "ver-001";
        avr.archivedBy = "admin";
        check(!avr.archivedBy.empty(), "ArchiveVersionRecordRequest");
    }

    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
