#include "ProjectServiceImpl.h"

#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectMetadata.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <filesystem>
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

std::filesystem::path createTempDir(const char* suffix)
{
    const auto tmp = std::filesystem::temp_directory_path()
        / (std::string("hy_test_engproj_") + suffix);
    std::filesystem::remove_all(tmp);
    std::filesystem::create_directories(tmp);
    return tmp;
}

}  // anonymous namespace

int main()
{
    std::cout << "=== test_ProjectService ===\n\n";

    // ── 1. 创建工程后能 getProject ────────────────────────
    {
        std::cout << "[Test 1] 创建工程后 getProject\n";
        const auto tmpDir = createTempDir("t1");

        auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
        huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));

        const auto meta = svc.createProject("测试工程", "描述", "tester");
        const auto doc = svc.getProject(meta.id.value);
        check(doc.has_value(), "getProject 返回有效文档");
        check(doc->metadata.name == "测试工程", "工程名称一致");

        std::filesystem::remove_all(tmpDir);
    }

    // ── 2. 持久化：销毁 Repository 后重新构造可读取 ──────
    {
        std::cout << "\n[Test 2] 持久化：重建 Repository 可读取工程\n";
        const auto tmpDir = createTempDir("t2");

        huayan::domain::engineering::ProjectDocument savedDoc;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));
            const auto meta = svc.createProject("持久化测试", "验证落盘", "tester");
            const auto doc = svc.getProject(meta.id.value);
            check(doc.has_value(), "创建成功");
            if (doc) savedDoc = doc.value();
        }

        // 重新构造
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc2(std::move(repo2));
            const auto doc2 = svc2.getProject(savedDoc.metadata.id.value);
            check(doc2.has_value(), "重建后 getProject 成功");
            check(doc2->metadata.name == "持久化测试", "名称一致");
            check(doc2->revisionNumber == 0, "revision 正确");
        }

        std::filesystem::remove_all(tmpDir);
    }

    // ── 3. updateProjectModel(baseRevision=0) 成功，revision 变为 1 ──
    {
        std::cout << "\n[Test 3] updateProjectModel 成功后 revision 递增\n";
        const auto tmpDir = createTempDir("t3");

        auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
        huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));

        const auto meta = svc.createProject("修订测试", "", "tester");

        huayan::domain::engineering::ProjectModel model;
        model.objects.push_back({"obj_001", "控制器", "Controller", ""});

        const auto updated = svc.updateProjectModel(
            meta.id.value, model, 0, "dev", "添加控制器");
        check(updated.status == huayan::domain::engineering::ProjectStatus::Active, "状态变为 Active");

        const auto doc = svc.getProject(meta.id.value);
        check(doc.has_value(), "getProject 成功");
        check(doc->revisionNumber == 1, "revision 为 1");
        check(doc->model.objects.size() == 1, "模型包含 1 个对象");
        check(doc->revisions.size() == 2, "修订记录为 2 条（创建+更新）");

        std::filesystem::remove_all(tmpDir);
    }

    // ── 4. baseRevision 冲突检测 ──────────────────────────
    {
        std::cout << "\n[Test 4] baseRevision 冲突：旧 base 保存失败\n";
        const auto tmpDir = createTempDir("t4");

        auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
        huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));

        const auto meta = svc.createProject("冲突测试", "", "tester");

        huayan::domain::engineering::ProjectModel model;
        model.objects.push_back({"obj_001", "控制器", "Controller", ""});

        // 第一次更新成功 (baseRevision=0)
        svc.updateProjectModel(meta.id.value, model, 0, "dev", "第一次更新");

        // 第二次使用旧的 baseRevision=0 更新，应该失败
        bool conflictCaught = false;
        try {
            svc.updateProjectModel(meta.id.value, model, 0, "dev", "第二次更新（应冲突）");
        } catch (const std::runtime_error& ex) {
            if (std::string(ex.what()).find("PROJECT_VERSION_CONFLICT") != std::string::npos) {
                conflictCaught = true;
            }
        }
        check(conflictCaught, "旧 baseRevision 导致 PROJECT_VERSION_CONFLICT");

        std::filesystem::remove_all(tmpDir);
    }

    // ── 5. 使用当前 revision 更新成功 ─────────────────────
    {
        std::cout << "\n[Test 5] 使用当前 revision 再更新成功\n";
        const auto tmpDir = createTempDir("t5");

        auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
        huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));

        const auto meta = svc.createProject("正确修订测试", "", "tester");

        huayan::domain::engineering::ProjectModel model;
        model.objects.push_back({"obj_001", "控制器", "Controller", ""});

        // 第一次
        svc.updateProjectModel(meta.id.value, model, 0, "dev", "添加控制器");

        // 获取当前 revision
        auto doc = svc.getProject(meta.id.value);
        check(doc.has_value(), "getProject 成功");
        int64_t currentRev = doc->revisionNumber;

        // 第二次更新（使用当前 revision）
        model.objects.push_back({"obj_002", "传感器", "Sensor", ""});
        const auto updated2 = svc.updateProjectModel(
            meta.id.value, model, currentRev, "dev", "添加传感器");

        const auto doc2 = svc.getProject(meta.id.value);
        check(doc2->revisionNumber == 2, "revision 递增到 2");
        check(doc2->model.objects.size() == 2, "模型包含 2 个对象");

        std::filesystem::remove_all(tmpDir);
    }

    // ── 6. validateProject 持久化 ─────────────────────────
    {
        std::cout << "\n[Test 6] validateProject 后重建 Repository 可读取校验结果\n";
        const auto tmpDir = createTempDir("t6");

        std::string projId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));
            const auto meta = svc.createProject("校验持久化", "", "tester");
            projId = meta.id.value;

            const auto result = svc.validateProject(projId);
            check(!result.summary.empty(), "校验结果有摘要");
        }

        // 重建后读取
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc2(std::move(repo2));
            const auto doc2 = svc2.getProject(projId);
            check(doc2.has_value(), "工程可读取");

            // validateProject 需要重新调用
            const auto result2 = svc2.validateProject(projId);
            check(!result2.summary.empty(), "重建后可重新校验");
        }

        std::filesystem::remove_all(tmpDir);
    }

    // ── 7. generateSnapshot 持久化 ────────────────────────
    {
        std::cout << "\n[Test 7] generateSnapshot 后重建 Repository 可读取快照\n";
        const auto tmpDir = createTempDir("t7");

        std::string snapId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));
            const auto meta = svc.createProject("快照持久化", "", "tester");

            // 添加模型对象，否则校验会有警告但不会阻断 generateSnapshot
            huayan::domain::engineering::ProjectModel model;
            model.objects.push_back({"obj_001", "设备", "Device", ""});
            svc.updateProjectModel(meta.id.value, model, 0, "dev", "添加设备");

            const auto snap = svc.generateSnapshot(meta.id.value);
            snapId = snap.snapshotId;
            check(!snapId.empty(), "快照 ID 非空");
        }

        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc2(std::move(repo2));
            const auto fetched = svc2.getSnapshot(snapId);
            check(fetched.has_value(), "重建后可读取快照");
            check(fetched->snapshotId == snapId, "快照 ID 一致");
        }

        std::filesystem::remove_all(tmpDir);
    }

    // ── 8. archiveProject 持久化 ──────────────────────────
    {
        std::cout << "\n[Test 8] archiveProject 后重建 Repository 工程仍为 Archived\n";
        const auto tmpDir = createTempDir("t8");

        std::string projId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));
            const auto meta = svc.createProject("归档持久化", "", "tester");
            projId = meta.id.value;

            const auto archived = svc.archiveProject(projId);
            check(archived.status == huayan::domain::engineering::ProjectStatus::Archived, "归档成功");
        }

        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc2(std::move(repo2));
            const auto doc2 = svc2.getProject(projId);
            check(doc2.has_value(), "重建后工程可读取");
            check(doc2->metadata.status == huayan::domain::engineering::ProjectStatus::Archived,
                  "状态仍为 Archived");
        }

        std::filesystem::remove_all(tmpDir);
    }

    // ── 9. addAssetReference / removeAssetReference 后落盘 ──
    {
        std::cout << "\n[Test 9] addAssetReference / removeAssetReference 落盘\n";
        const auto tmpDir = createTempDir("t9");

        std::string projId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));
            const auto meta = svc.createProject("资产引用持久化", "", "tester");
            projId = meta.id.value;

            check(svc.addAssetReference(projId, "asset_001", "1.0", "pkg_std"), "添加引用成功");

            const auto doc = svc.getProject(projId);
            check(doc->assetReferences.size() == 1, "有一条引用");
            check(doc->metadata.updatedAt > 0, "updatedAt 已更新");
        }

        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc2(std::move(repo2));
            const auto doc2 = svc2.getProject(projId);
            check(doc2.has_value(), "重建后可读取");
            check(doc2->assetReferences.size() == 1, "引用已持久化");
            check(doc2->assetReferences[0].assetId == "asset_001", "引用 ID 正确");

            check(svc2.removeAssetReference(projId, "asset_001"), "移除引用成功");
        }

        {
            auto repo3 = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc3(std::move(repo3));
            const auto doc3 = svc3.getProject(projId);
            check(doc3->assetReferences.empty(), "引用移除已持久化");
        }

        std::filesystem::remove_all(tmpDir);
    }

    // ── 10. 边界情况 ──────────────────────────────────────
    {
        std::cout << "\n[Test 10] 边界情况\n";
        const auto tmpDir = createTempDir("t10");

        auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
        huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));

        const auto notFound = svc.getProject("nonexistent");
        check(!notFound.has_value(), "不存在的工程返回 nullopt");

        std::filesystem::remove_all(tmpDir);
    }

    // ── 统计 ──────────────────────────────────────────────
    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
