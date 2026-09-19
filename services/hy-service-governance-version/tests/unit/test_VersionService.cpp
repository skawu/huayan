#include "VersionServiceImpl.h"

#include <huayan/infrastructure/governance/VersionRepository.h>

#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

int testCount = 0;
int passCount = 0;

void check(bool condition, const char* name) {
    ++testCount;
    if (condition) { ++passCount; std::cout << "  ✓ " << name << '\n'; }
    else { std::cout << "  ✗ " << name << '\n'; }
}

bool containsCode(const std::string& msg, const std::string& code) {
    return msg.find(code) != std::string::npos;
}

std::filesystem::path makeTempRoot(const char* suffix) {
    auto root = std::filesystem::temp_directory_path()
        / (std::string("huayan_version_test_") + suffix);
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}

auto makeRepo(const std::filesystem::path& root) {
    return std::make_unique<huayan::infrastructure::governance::VersionRepository>(
        root / "records", root / "constraints", root / "rules",
        root / "matrices", root / "audits", root / "archives");
}

}  // namespace

int main() {
    // ── Test 1: RegisterVersion 成功 ───────────────────────
    {
        std::cout << "[Test 1] RegisterVersion 成功\n";
        const auto root = makeTempRoot("t1");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::RegisterVersionRequest req;
        req.componentType = "service";
        req.componentName = "hy-runtime";
        req.version = "1.0.0";
        req.versionScheme = "semver";
        req.source = "hy-service-governance-version";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-001";

        auto record = svc.registerVersion(req);
        check(!record.versionId.empty(), "versionId 非空");
        check(record.status == "registered", "status=registered");
        check(record.version == "1.0.0", "version 一致");
        std::filesystem::remove_all(root);
    }

    // ── Test 2: RegisterVersion 幂等 ──────────────────────
    {
        std::cout << "\n[Test 2] RegisterVersion 幂等\n";
        const auto root = makeTempRoot("t2");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::RegisterVersionRequest req;
        req.componentType = "service";
        req.componentName = "hy-runtime";
        req.version = "1.0.0";
        req.versionScheme = "semver";
        req.source = "test";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-same";

        auto r1 = svc.registerVersion(req);
        auto r2 = svc.registerVersion(req);
        check(r1.versionId == r2.versionId, "相同 idempotencyKey 返回相同 versionId");
        std::filesystem::remove_all(root);
    }

    // ── Test 3: 版本号非法 ────────────────────────────────
    {
        std::cout << "\n[Test 3] 版本号非法\n";
        const auto root = makeTempRoot("t3");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::RegisterVersionRequest req;
        req.componentType = "service";
        req.componentName = "hy-runtime";
        req.version = "invalid-version!!!";
        req.versionScheme = "semver";
        req.source = "test";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-verfmt";

        bool caught = false;
        try { svc.registerVersion(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "VERSION_FORMAT_INVALID"); }
        check(caught, "返回 VERSION_FORMAT_INVALID");
        std::filesystem::remove_all(root);
    }

    // ── Test 4: 组件类型非法 ──────────────────────────────
    {
        std::cout << "\n[Test 4] 组件类型非法\n";
        const auto root = makeTempRoot("t4");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::RegisterVersionRequest req;
        req.componentType = "invalid-type";
        req.componentName = "hy-runtime";
        req.version = "1.0.0";
        req.versionScheme = "semver";
        req.source = "test";
        req.requestedBy = "tester";
        req.idempotencyKey = "idem-ctype";

        bool caught = false;
        try { svc.registerVersion(req); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "VERSION_COMPONENT_TYPE_INVALID"); }
        check(caught, "返回 VERSION_COMPONENT_TYPE_INVALID");
        std::filesystem::remove_all(root);
    }

    // ── Test 5: GetVersionRecord 成功 ─────────────────────
    {
        std::cout << "\n[Test 5] GetVersionRecord 成功\n";
        const auto root = makeTempRoot("t5");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::RegisterVersionRequest req;
        req.componentType = "service"; req.componentName = "hy-runtime";
        req.version = "2.0.0"; req.versionScheme = "semver";
        req.source = "test"; req.requestedBy = "tester";
        req.idempotencyKey = "idem-get";

        auto record = svc.registerVersion(req);
        auto got = svc.getVersionRecord(record.versionId);
        check(got.has_value(), "get 成功");
        check(got->version == "2.0.0", "version 一致");
        std::filesystem::remove_all(root);
    }

    // ── Test 6: ListVersionRecords 过滤 ──────────────────
    {
        std::cout << "\n[Test 6] ListVersionRecords 过滤\n";
        const auto root = makeTempRoot("t6");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        auto reg = [&](const std::string& name, const std::string& ver, const std::string& key) {
            huayan::domain::governance::RegisterVersionRequest req;
            req.componentType = "service"; req.componentName = name;
            req.version = ver; req.versionScheme = "semver";
            req.source = "test"; req.requestedBy = "tester";
            req.idempotencyKey = key; return svc.registerVersion(req);
        };
        reg("svc-A", "1.0.0", "ik-a");
        reg("svc-B", "2.0.0", "ik-b");
        reg("svc-A", "3.0.0", "ik-aa");

        auto byName = svc.listVersionRecords("", "svc-A", "");
        check(byName.size() == 2, "按 componentName 过滤");

        auto byType = svc.listVersionRecords("service", "", "");
        check(byType.size() >= 3, "按 componentType 过滤");

        auto byStatus = svc.listVersionRecords("", "", "registered");
        check(!byStatus.empty(), "按 status 过滤");
        std::filesystem::remove_all(root);
    }

    // ── Test 7: UpdateVersionStatus 成功 ──────────────────
    {
        std::cout << "\n[Test 7] UpdateVersionStatus 成功\n";
        const auto root = makeTempRoot("t7");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::RegisterVersionRequest req;
        req.componentType = "service"; req.componentName = "hy-runtime";
        req.version = "1.0.0"; req.versionScheme = "semver";
        req.source = "test"; req.requestedBy = "tester";
        req.idempotencyKey = "idem-status";
        auto record = svc.registerVersion(req);

        huayan::domain::governance::UpdateVersionStatusRequest ureq;
        ureq.versionId = record.versionId;
        ureq.newStatus = "active";
        ureq.m_operator = "admin";
        auto updated = svc.updateVersionStatus(ureq);
        check(updated.status == "active", "status=active");

        ureq.newStatus = "deprecated";
        updated = svc.updateVersionStatus(ureq);
        check(updated.status == "deprecated", "status=deprecated");

        ureq.newStatus = "blocked";
        updated = svc.updateVersionStatus(ureq);
        check(updated.status == "blocked", "status=blocked");
        std::filesystem::remove_all(root);
    }

    // ── Test 8: 非法状态变更 ─────────────────────────────
    {
        std::cout << "\n[Test 8] 非法状态变更\n";
        const auto root = makeTempRoot("t8");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::RegisterVersionRequest req;
        req.componentType = "service"; req.componentName = "hy-runtime";
        req.version = "1.0.0"; req.versionScheme = "semver";
        req.source = "test"; req.requestedBy = "tester";
        req.idempotencyKey = "idem-illegal";
        auto record = svc.registerVersion(req);

        huayan::domain::governance::UpdateVersionStatusRequest ureq;
        ureq.versionId = record.versionId;
        ureq.newStatus = "archived"; // registered → archived is allowed per state machine
        ureq.m_operator = "admin";

        // Try a truly invalid transition: archived → active
        auto activeRec = svc.updateVersionStatus(ureq);
        check(activeRec.status == "archived", "registered→archived 成功");

        ureq.newStatus = "active"; // archived → active is NOT allowed
        bool caught = false;
        try { svc.updateVersionStatus(ureq); }
        catch (const std::exception& ex) { caught = containsCode(ex.what(), "VERSION_RECORD_STATUS_INVALID"); }
        check(caught, "archived→active 返回 VERSION_RECORD_STATUS_INVALID");
        std::filesystem::remove_all(root);
    }

    // ── Test 9: CreateVersionConstraint 成功 ──────────────
    {
        std::cout << "\n[Test 9] CreateVersionConstraint 成功\n";
        const auto root = makeTempRoot("t9");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateVersionConstraintRequest req;
        req.componentName = "hy-runtime";
        req.minVersion = "1.0.0";
        req.maxVersion = "3.0.0";
        req.createdBy = "admin";

        auto constraint = svc.createVersionConstraint(req);
        check(!constraint.constraintId.empty(), "constraintId 非空");
        check(constraint.minVersion == "1.0.0", "minVersion");
        check(constraint.status == "active", "status=active");
        std::filesystem::remove_all(root);
    }

    // ── Test 10: CreateCompatibilityRule 成功 ─────────────
    {
        std::cout << "\n[Test 10] CreateCompatibilityRule 成功\n";
        const auto root = makeTempRoot("t10");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateCompatibilityRuleRequest req;
        req.sourceRef.componentType = "service";
        req.targetRef.componentType = "runtime-package";
        req.scenario = "release";
        req.level = "compatible";
        req.priority = 100;
        req.createdBy = "admin";

        auto rule = svc.createCompatibilityRule(req);
        check(!rule.ruleId.empty(), "ruleId 非空");
        check(rule.status == "active", "status=active");
        check(rule.level == "compatible", "level=compatible");

        auto matrix = svc.getCompatibilityMatrix("release");
        check(matrix.has_value(), "矩阵存在");
        std::filesystem::remove_all(root);
    }

    // ── Test 11: UpdateCompatibilityRule 成功 ─────────────
    {
        std::cout << "\n[Test 11] UpdateCompatibilityRule 成功\n";
        const auto root = makeTempRoot("t11");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateCompatibilityRuleRequest req;
        req.sourceRef.componentType = "service";
        req.targetRef.componentType = "runtime-package";
        req.scenario = "release";
        req.level = "compatible";
        req.createdBy = "admin";
        auto rule = svc.createCompatibilityRule(req);

        huayan::domain::governance::UpdateCompatibilityRuleRequest ureq;
        ureq.ruleId = rule.ruleId;
        ureq.newStatus = "disabled";
        ureq.m_operator = "admin";
        auto updated = svc.updateCompatibilityRule(ureq);
        check(updated.status == "disabled", "status=disabled");

        ureq.newStatus = "archived";
        updated = svc.updateCompatibilityRule(ureq);
        check(updated.status == "archived", "status=archived");
        std::filesystem::remove_all(root);
    }

    // ── Test 12: CheckCompatibility compatible ────────────
    {
        std::cout << "\n[Test 12] CheckCompatibility compatible\n";
        const auto root = makeTempRoot("t12");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateCompatibilityRuleRequest req;
        req.sourceRef.componentType = "service";
        req.targetRef.componentType = "runtime-package";
        req.scenario = "release";
        req.level = "compatible";
        req.createdBy = "admin";
        svc.createCompatibilityRule(req);

        huayan::domain::governance::CheckCompatibilityRequest checkReq;
        checkReq.sourceRef.componentType = "service";
        checkReq.targetRef.componentType = "runtime-package";
        checkReq.scenario = "release";
        checkReq.requestedBy = "tester";

        auto result = svc.checkCompatibility(checkReq);
        check(result.passed == true, "passed=true");
        check(result.level == "compatible", "level=compatible");
        std::filesystem::remove_all(root);
    }

    // ── Test 13: CheckCompatibility warning ───────────────
    {
        std::cout << "\n[Test 13] CheckCompatibility warning\n";
        const auto root = makeTempRoot("t13");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateCompatibilityRuleRequest req;
        req.sourceRef.componentType = "service";
        req.targetRef.componentType = "runtime-package";
        req.scenario = "release";
        req.level = "warning";
        req.message = "deprecated api";
        req.createdBy = "admin";
        svc.createCompatibilityRule(req);

        huayan::domain::governance::CheckCompatibilityRequest checkReq;
        checkReq.sourceRef.componentType = "service";
        checkReq.targetRef.componentType = "runtime-package";
        checkReq.scenario = "release";
        checkReq.requestedBy = "tester";

        auto result = svc.checkCompatibility(checkReq);
        check(result.passed == true, "passed=true");
        check(result.level == "warning", "level=warning");
        check(!result.warnings.empty(), "有 warnings");
        std::filesystem::remove_all(root);
    }

    // ── Test 14: CheckCompatibility blocked ───────────────
    {
        std::cout << "\n[Test 14] CheckCompatibility blocked\n";
        const auto root = makeTempRoot("t14");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateCompatibilityRuleRequest req;
        req.sourceRef.componentType = "service";
        req.targetRef.componentType = "runtime-package";
        req.scenario = "release";
        req.level = "blocked";
        req.createdBy = "admin";
        svc.createCompatibilityRule(req);

        huayan::domain::governance::CheckCompatibilityRequest checkReq;
        checkReq.sourceRef.componentType = "service";
        checkReq.targetRef.componentType = "runtime-package";
        checkReq.scenario = "release";
        checkReq.requestedBy = "tester";

        auto result = svc.checkCompatibility(checkReq);
        check(result.passed == false, "passed=false");
        check(result.level == "blocked", "level=blocked");
        check(!result.errors.empty(), "有 errors");
        std::filesystem::remove_all(root);
    }

    // ── Test 15: CheckCompatibility 未命中规则默认 blocked
    {
        std::cout << "\n[Test 15] CheckCompatibility 未命中规则默认 blocked\n";
        const auto root = makeTempRoot("t15");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CheckCompatibilityRequest checkReq;
        checkReq.sourceRef.componentType = "service";
        checkReq.targetRef.componentType = "runtime-package";
        checkReq.scenario = "release";
        checkReq.requestedBy = "tester";

        auto result = svc.checkCompatibility(checkReq);
        check(result.passed == false, "passed=false");
        check(result.level == "blocked", "level=blocked");
        check(!result.errors.empty(), "errors 含默认阻断信息");
        std::filesystem::remove_all(root);
    }

    // ── Test 16: CheckUpgradeConstraint 允许升级 ─────────
    {
        std::cout << "\n[Test 16] CheckUpgradeConstraint 允许升级\n";
        const auto root = makeTempRoot("t16");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CheckUpgradeConstraintRequest req;
        req.componentName = "hy-runtime";
        req.currentVersion = "1.0.0";
        req.targetVersion = "2.0.0";
        req.scenario = "upgrade";
        req.m_operator = "tester";

        auto result = svc.checkUpgradeConstraint(req);
        check(result.passed == true, "passed=true");
        check(result.summary == "upgrade_allowed", "summary=upgrade_allowed");
        std::filesystem::remove_all(root);
    }

    // ── Test 17: CheckUpgradeConstraint blocked ───────────
    {
        std::cout << "\n[Test 17] CheckUpgradeConstraint blocked\n";
        const auto root = makeTempRoot("t17");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CheckUpgradeConstraintRequest req;
        req.componentName = "hy-runtime";
        req.currentVersion = "2.0.0";
        req.targetVersion = "1.0.0"; // downgrade
        req.scenario = "upgrade";
        req.m_operator = "tester";

        auto result = svc.checkUpgradeConstraint(req);
        check(result.passed == false, "passed=false (downgrade blocked)");
        std::filesystem::remove_all(root);
    }

    // ── Test 18: 兼容性校验生成审计记录 ──────────────────
    {
        std::cout << "\n[Test 18] 兼容性校验生成审计记录\n";
        const auto root = makeTempRoot("t18");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CheckCompatibilityRequest checkReq;
        checkReq.sourceRef.componentType = "service";
        checkReq.sourceRef.componentName = "svc1";
        checkReq.targetRef.componentType = "runtime-package";
        checkReq.scenario = "release";
        checkReq.requestedBy = "tester";
        svc.checkCompatibility(checkReq);

        auto audits = svc.listVersionAuditRecords("", "");
        check(!audits.empty(), "有审计记录");
        check(audits[0].action == "compatibility_check", "action=compatibility_check");
        std::filesystem::remove_all(root);
    }

    // ── Test 19: 升级约束校验生成审计记录 ─────────────────
    {
        std::cout << "\n[Test 19] 升级约束校验生成审计记录\n";
        const auto root = makeTempRoot("t19");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CheckUpgradeConstraintRequest req;
        req.componentName = "hy-runtime";
        req.currentVersion = "1.0.0";
        req.targetVersion = "2.0.0";
        req.scenario = "upgrade";
        req.m_operator = "tester";
        svc.checkUpgradeConstraint(req);

        auto audits = svc.listVersionAuditRecords("", "");
        check(!audits.empty(), "有审计记录");
        check(audits[0].action == "upgrade_check", "action=upgrade_check");
        std::filesystem::remove_all(root);
    }

    // ── Test 20: ArchiveVersionRecord 成功 ────────────────
    {
        std::cout << "\n[Test 20] ArchiveVersionRecord 成功\n";
        const auto root = makeTempRoot("t20");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::RegisterVersionRequest req;
        req.componentType = "service"; req.componentName = "hy-runtime";
        req.version = "1.0.0"; req.versionScheme = "semver";
        req.source = "test"; req.requestedBy = "tester";
        req.idempotencyKey = "idem-archive";
        auto record = svc.registerVersion(req);

        huayan::domain::governance::UpdateVersionStatusRequest ureq;
        ureq.versionId = record.versionId;
        ureq.newStatus = "active";
        ureq.m_operator = "admin";
        svc.updateVersionStatus(ureq);

        ureq.newStatus = "deprecated";
        svc.updateVersionStatus(ureq);

        ureq.newStatus = "blocked";
        svc.updateVersionStatus(ureq);

        huayan::domain::governance::ArchiveVersionRecordRequest areq;
        areq.versionId = record.versionId;
        areq.archivedBy = "admin";
        auto archive = svc.archiveVersionRecord(areq);
        check(archive.success == true, "归档成功");

        auto archived = svc.getVersionRecord(record.versionId);
        check(archived->status == "archived", "状态为 archived");
        std::filesystem::remove_all(root);
    }

    // ── Test 21: ID 路径逃逸拒绝 ──────────────────────────
    {
        std::cout << "\n[Test 21] ID 路径逃逸拒绝\n";
        const auto root = makeTempRoot("t21");
        auto repo = makeRepo(root);

        bool caughtSlash = false;
        try { repo->getVersionRecord("../escape"); }
        catch (const std::exception& ex) { caughtSlash = containsCode(ex.what(), "VERSION_PARAM_ERROR"); }
        check(caughtSlash, "../escape 被拒绝");

        bool caughtEmpty = false;
        try { repo->getVersionRecord(""); }
        catch (const std::exception& ex) { caughtEmpty = containsCode(ex.what(), "VERSION_PARAM_ERROR"); }
        check(caughtEmpty, "空 ID 被拒绝");

        bool caughtBackslash = false;
        try { repo->getCompatibilityRule("a\\b"); }
        catch (const std::exception& ex) { caughtBackslash = containsCode(ex.what(), "VERSION_PARAM_ERROR"); }
        check(caughtBackslash, "a\\b 被拒绝");

        std::filesystem::remove_all(root);
    }

    // ── Test 22: 重启恢复 VersionRecord ────────────────────
    {
        std::cout << "\n[Test 22] 重启恢复 VersionRecord\n";
        const auto root = makeTempRoot("t22");
        std::string versionId;
        {
            auto repo = makeRepo(root);
            huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

            huayan::domain::governance::RegisterVersionRequest req;
            req.componentType = "service"; req.componentName = "hy-runtime";
            req.version = "1.0.0"; req.versionScheme = "semver";
            req.source = "test"; req.requestedBy = "tester";
            req.idempotencyKey = "idem-restore";
            auto record = svc.registerVersion(req);
            versionId = record.versionId;
        }
        {
            auto repo2 = makeRepo(root);
            auto restored = repo2->getVersionRecord(versionId);
            check(restored.has_value(), "重建后 record 存在");
            check(restored->version == "1.0.0", "version 恢复");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 23: 重启恢复 Rule + Matrix + Audit + Archive ──
    {
        std::cout << "\n[Test 23] 重启恢复 Rule/Matrix/Audit/Archive\n";
        const auto root = makeTempRoot("t23");
        std::string ruleId, matrixScenario;
        {
            auto repo = makeRepo(root);
            huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

            huayan::domain::governance::CreateCompatibilityRuleRequest req;
            req.sourceRef.componentType = "service";
            req.targetRef.componentType = "runtime-package";
            req.scenario = "deploy";
            req.level = "compatible";
            req.createdBy = "admin";
            auto rule = svc.createCompatibilityRule(req);
            ruleId = rule.ruleId;
            matrixScenario = req.scenario;

            huayan::domain::governance::CheckCompatibilityRequest checkReq;
            checkReq.sourceRef.componentType = "service";
            checkReq.targetRef.componentType = "runtime-package";
            checkReq.scenario = "deploy";
            checkReq.requestedBy = "tester";
            svc.checkCompatibility(checkReq);

            huayan::domain::governance::ArchiveVersionRecordRequest areq;
            areq.versionId = svc.registerVersion({
                "service", "hy-runtime", "1.0.0", "semver", "", "", "test", {},
                "tester", "idem-arc-restore"
            }).versionId;
            auto record = svc.getVersionRecord(areq.versionId);
            huayan::domain::governance::UpdateVersionStatusRequest ureq;
            ureq.versionId = record->versionId;
            ureq.newStatus = "blocked";
            ureq.m_operator = "admin";
            svc.updateVersionStatus(ureq);
            areq.archivedBy = "admin";
            svc.archiveVersionRecord(areq);
        }
        {
            auto repo2 = makeRepo(root);
            auto rule = repo2->getCompatibilityRule(ruleId);
            check(rule.has_value(), "重建后 rule 存在");

            auto matrix = repo2->getCompatibilityMatrix(matrixScenario);
            check(matrix.has_value(), "重建后 matrix 存在");

            auto audits = repo2->listVersionAuditRecords("", "");
            check(!audits.empty(), "重建后 audit 存在");
        }
        std::filesystem::remove_all(root);
    }

    // ── Test 24: CheckCompatibility 不同 componentName 不得误命中 ───
    {
        std::cout << "\n[Test 24] CheckCompatibility 不同 componentName 不得误命中\n";
        const auto root = makeTempRoot("t24");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateCompatibilityRuleRequest creq;
        creq.sourceRef.componentType = "service";
        creq.sourceRef.componentName = "svcA";
        creq.targetRef.componentType = "runtime-package";
        creq.targetRef.componentName = "pkgA";
        creq.scenario = "release";
        creq.level = "compatible";
        creq.createdBy = "admin";
        svc.createCompatibilityRule(creq);

        huayan::domain::governance::CheckCompatibilityRequest checkReq;
        checkReq.sourceRef.componentType = "service";
        checkReq.sourceRef.componentName = "svcB";
        checkReq.targetRef.componentType = "runtime-package";
        checkReq.targetRef.componentName = "pkgB";
        checkReq.scenario = "release";
        checkReq.requestedBy = "tester";

        auto result = svc.checkCompatibility(checkReq);
        check(result.passed == false, "svcB/pkgB 未命中规则时 passed=false");
        check(result.level == "blocked", "默认 blocked");
        std::filesystem::remove_all(root);
    }

    // ── Test 25: CheckCompatibility 不同 version 不得误命中 ─────────
    {
        std::cout << "\n[Test 25] CheckCompatibility 不同 version 不得误命中\n";
        const auto root = makeTempRoot("t25");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateCompatibilityRuleRequest creq;
        creq.sourceRef.componentType = "service";
        creq.sourceRef.componentName = "svcA";
        creq.sourceRef.version = "1.0.0";
        creq.targetRef.componentType = "runtime-package";
        creq.scenario = "release";
        creq.level = "compatible";
        creq.createdBy = "admin";
        svc.createCompatibilityRule(creq);

        huayan::domain::governance::CheckCompatibilityRequest checkReq;
        checkReq.sourceRef.componentType = "service";
        checkReq.sourceRef.componentName = "svcA";
        checkReq.sourceRef.version = "2.0.0";
        checkReq.targetRef.componentType = "runtime-package";
        checkReq.scenario = "release";
        checkReq.requestedBy = "tester";

        auto result = svc.checkCompatibility(checkReq);
        check(result.passed == false, "不同 version 未命中");
        check(result.level == "blocked", "默认 blocked");
        std::filesystem::remove_all(root);
    }

    // ── Test 26: CheckCompatibility 不同 contractVersion 不得误命中 ─
    {
        std::cout << "\n[Test 26] CheckCompatibility 不同 contractVersion 不得误命中\n";
        const auto root = makeTempRoot("t26");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateCompatibilityRuleRequest creq;
        creq.sourceRef.componentType = "service";
        creq.sourceRef.contractVersion = "v2";
        creq.targetRef.componentType = "runtime-package";
        creq.scenario = "release";
        creq.level = "compatible";
        creq.createdBy = "admin";
        svc.createCompatibilityRule(creq);

        huayan::domain::governance::CheckCompatibilityRequest checkReq;
        checkReq.sourceRef.componentType = "service";
        checkReq.sourceRef.contractVersion = "v1";
        checkReq.targetRef.componentType = "runtime-package";
        checkReq.scenario = "release";
        checkReq.requestedBy = "tester";

        auto result = svc.checkCompatibility(checkReq);
        check(result.passed == false, "不同 contractVersion 未命中");
        check(result.level == "blocked", "默认 blocked");
        std::filesystem::remove_all(root);
    }

    // ── Test 27: CheckUpgradeConstraint 应用 blockedRange ─────────
    {
        std::cout << "\n[Test 27] CheckUpgradeConstraint 应用 blockedRange\n";
        const auto root = makeTempRoot("t27");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateVersionConstraintRequest vcreq;
        vcreq.componentName = "hy-runtime";
        vcreq.blockedRange = "1.5-1.9";
        vcreq.createdBy = "admin";
        svc.createVersionConstraint(vcreq);

        huayan::domain::governance::CheckUpgradeConstraintRequest req;
        req.componentName = "hy-runtime";
        req.currentVersion = "1.0.0";
        req.targetVersion = "1.6.0";
        req.scenario = "upgrade";
        req.m_operator = "tester";

        auto result = svc.checkUpgradeConstraint(req);
        check(result.passed == false, "blockedRange 命中时 passed=false");
        check(!result.errors.empty(), "errors 含 VERSION_UPGRADE_BLOCKED");
        std::filesystem::remove_all(root);
    }

    // ── Test 28: CheckUpgradeConstraint 应用 minVersion/maxVersion ─
    {
        std::cout << "\n[Test 28] CheckUpgradeConstraint 应用 minVersion/maxVersion\n";
        const auto root = makeTempRoot("t28");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateVersionConstraintRequest vcreq;
        vcreq.componentName = "hy-runtime";
        vcreq.minVersion = "1.0.0";
        vcreq.maxVersion = "3.0.0";
        vcreq.createdBy = "admin";
        svc.createVersionConstraint(vcreq);

        huayan::domain::governance::CheckUpgradeConstraintRequest req;
        req.componentName = "hy-runtime";
        req.currentVersion = "1.0.0";
        req.targetVersion = "3.5.0";
        req.scenario = "upgrade";
        req.m_operator = "tester";
        auto result = svc.checkUpgradeConstraint(req);
        check(result.passed == false, "targetVersion 超 maxVersion 时 passed=false");

        req.targetVersion = "0.5.0";
        result = svc.checkUpgradeConstraint(req);
        check(result.passed == false, "targetVersion 小于 minVersion 时 passed=false");

        req.targetVersion = "2.0.0";
        result = svc.checkUpgradeConstraint(req);
        check(result.passed == true, "targetVersion 在范围内时 passed=true");
        std::filesystem::remove_all(root);
    }

    // ── Test 29: CheckUpgradeConstraint 应用 allowedRange ─────────
    {
        std::cout << "\n[Test 29] CheckUpgradeConstraint 应用 allowedRange\n";
        const auto root = makeTempRoot("t29");
        auto repo = makeRepo(root);
        huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

        huayan::domain::governance::CreateVersionConstraintRequest vcreq;
        vcreq.componentName = "hy-runtime";
        vcreq.allowedRange = "1.0-2.0,3.0-4.0";
        vcreq.createdBy = "admin";
        svc.createVersionConstraint(vcreq);

        huayan::domain::governance::CheckUpgradeConstraintRequest req;
        req.componentName = "hy-runtime";
        req.currentVersion = "1.0.0";
        req.targetVersion = "2.5.0";
        req.scenario = "upgrade";
        req.m_operator = "tester";
        auto result = svc.checkUpgradeConstraint(req);
        check(result.passed == false, "targetVersion 不在 allowedRange 时 passed=false");

        req.targetVersion = "3.5.0";
        result = svc.checkUpgradeConstraint(req);
        check(result.passed == true, "targetVersion 在 allowedRange 时 passed=true");
        std::filesystem::remove_all(root);
    }

    // ── Test 30: VersionRecord.metadata 重启恢复 ──────────────────
    {
        std::cout << "\n[Test 30] VersionRecord.metadata 重启恢复\n";
        const auto root = makeTempRoot("t30");
        std::string versionId;
        {
            auto repo = makeRepo(root);
            huayan::service::governanceversion::VersionServiceImpl svc(std::move(repo));

            huayan::domain::governance::RegisterVersionRequest req;
            req.componentType = "service"; req.componentName = "hy-runtime";
            req.version = "1.0.0"; req.versionScheme = "semver";
            req.source = "test"; req.requestedBy = "tester";
            req.idempotencyKey = "idem-metadata";
            req.metadata["branch"] = "main";
            req.metadata["commit"] = "abc123";
            req.metadata["buildNumber"] = "42";
            auto record = svc.registerVersion(req);
            check(record.metadata.size() == 3, "metadata 3 个键值对");
            check(record.metadata["branch"] == "main", "metadata.branch 正确");
            versionId = record.versionId;
        }
        {
            auto repo2 = makeRepo(root);
            auto restored = repo2->getVersionRecord(versionId);
            check(restored.has_value(), "重建后 record 存在");
            check(restored->metadata.size() == 3, "重建后 metadata 3 个键值对");
            check(restored->metadata["branch"] == "main", "重建后 metadata.branch 正确");
            check(restored->metadata["commit"] == "abc123", "重建后 metadata.commit 正确");
            check(restored->metadata["buildNumber"] == "42", "重建后 metadata.buildNumber 正确");
        }
        std::filesystem::remove_all(root);
    }

    // ── 统计 ──────────────────────────────────────────────
    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
