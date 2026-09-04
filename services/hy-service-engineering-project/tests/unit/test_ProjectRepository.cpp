#include <huayan/application/engineering/IProjectRepository.h>
#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectMetadata.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>

#include <cstdio>
#include <iostream>
#include <string>

namespace {

int testCount = 0;
int passCount = 0;

void check(bool condition, const char* name)
{
    ++testCount;
    if (condition) {
        ++passCount;
        std::cout << "  ✓ " << name << '\n';
    } else {
        std::cout << "  ✗ " << name << '\n';
    }
}

}  // anonymous namespace

int main()
{
    std::cout << "=== test_ProjectRepository ===\n\n";

    // ── 1. 域对象：工程元数据 ────────────────────────────
    {
        std::cout << "[Domain] 工程元数据\n";

        huayan::domain::engineering::ProjectMetadata meta;
        meta.id.value = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";  // 合法 lowercase RFC 9562 UUIDv4
        meta.name = "测试工程";
        meta.status = huayan::domain::engineering::ProjectStatus::Draft;
        meta.createdBy = "tester";
        meta.createdAt = 1000;

        check(meta.id.value == "3f2504e0-4f89-41d3-9a0c-0305e82c3301", "ID 设置");
        check(meta.name == "测试工程", "名称设置");
        check(!meta.id.empty(), "ID 非空检查");
        check(meta.id.operator bool(), "ID bool 转换");
        check(std::string(huayan::domain::engineering::toString(meta.status)) == "draft", "状态转字符串");
    }

    // ── 2. 域对象：工程文档 ──────────────────────────────
    {
        std::cout << "\n[Domain] 工程文档\n";

        huayan::domain::engineering::ProjectDocument doc;
        doc.metadata.id.value = "4f2504e0-4f89-41d3-9a0c-0305e82c3302";  // 合法 UUID
        doc.metadata.name = "测试工程 2";
        doc.schemaVersion = "1.0.0";
        doc.revision.sequence = 0;

        check(huayan::domain::engineering::isValidProjectDocument(doc), "有效工程文档检查");

        huayan::domain::engineering::ProjectDocument emptyDoc;
        check(!huayan::domain::engineering::isValidProjectDocument(emptyDoc), "空工程文档检查");
    }

    // ── 3. 域对象：校验结果 ──────────────────────────────
    {
        std::cout << "\n[Domain] 校验结果\n";

        huayan::domain::engineering::ModelValidationResult result;
        result.projectId = "proj_003";
        result.revision = 1;

        check(huayan::domain::engineering::isValidationPassed(result), "无阻断项时校验通过");

        huayan::domain::engineering::ValidationItem blocker;
        blocker.severity = huayan::domain::engineering::ValidationSeverity::Blocker;
        blocker.code = "E-001";
        blocker.message = "阻断测试";
        result.blockers.push_back(std::move(blocker));

        check(!huayan::domain::engineering::isValidationPassed(result), "有阻断项时校验不通过");
    }

    // ── 4. 域对象：ProjectSnapshot ────────────────────────
    {
        std::cout << "\n[Domain] ProjectSnapshot\n";

        huayan::domain::engineering::ProjectSnapshot snap;
        snap.snapshotId = "snap_test_001";
        snap.projectId = "proj_004";
        snap.revision = 5;
        snap.createdAt = 2000;

        check(snap.snapshotId == "snap_test_001", "快照 ID 设置");
        check(snap.revision == 5, "快照修订号");
    }

    // ── 5. 域对象：ProjectRevision ───────────────────────
    {
        std::cout << "\n[Domain] ProjectRevision\n";

        huayan::domain::engineering::ProjectRevision rev;
        rev.revision = 3;
        rev.createdBy = "dev";
        rev.createdAt = 3000;
        rev.changeSummary = "添加标签绑定";
        rev.preChangeRevision = 2;

        check(rev.revision == 3, "修订号 3");
        check(rev.preChangeRevision == 2, "前序修订号 2");
    }

    // ── 6. 定界符转字符串 ────────────────────────────────
    {
        std::cout << "\n[Domain] toString\n";

        check(std::string(huayan::domain::engineering::toString(
            huayan::domain::engineering::ValidationSeverity::Blocker)) == "blocker", "Blocker 字符串");
        check(std::string(huayan::domain::engineering::toString(
            huayan::domain::engineering::ValidationSeverity::Suggestion)) == "suggestion", "Suggestion 字符串");
        check(std::string(huayan::domain::engineering::toString(
            huayan::domain::engineering::ProjectStatus::Frozen)) == "frozen", "Frozen 字符串");
        check(std::string(huayan::domain::engineering::toString(
            huayan::domain::engineering::ProjectStatus::Archived)) == "archived", "Archived 字符串");
    }

    // ── 统计 ──────────────────────────────────────────────
    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
