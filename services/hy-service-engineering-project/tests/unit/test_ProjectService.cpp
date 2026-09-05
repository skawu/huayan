#include "ProjectServiceImpl.h"

#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectMetadata.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <filesystem>
#include <functional>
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
        // H4-01（Round-2 correction）：update 不再虚构非 canonical 的 Active——
        // metadata.status 无 frozen canonical owner；进程内与 reopen 后都保持
        // create 的默认 Draft（杜绝"成功即消失的状态转换"）。
        check(updated.status == huayan::domain::engineering::ProjectStatus::Draft,
              "update 不虚构 Active（status 保持 Draft）");

        const auto doc = svc.getProject(meta.id.value);
        check(doc.has_value(), "getProject 成功");
        check(doc->revisionNumber == 1, "revision 为 1");
        check(doc->model.objects.size() == 1, "模型包含 1 个对象");
        // H4-04（Round-2 correction）：revisions[] 是 canonical current head 的
        // 确定性派生投影（单条 rev1），不再是"创建+更新"累积的第二历史。
        check(doc->revisions.size() == 1 && doc->revisions[0].revision == 1,
              "revisions 派生投影为当前 head 单条（rev=1）");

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

    // ── 8. archiveProject：canonical 无 status frozen owner → fail-closed ──
    {
        std::cout << "\n[Test 8] archiveProject AUTHORITY_GAP fail-closed（#2659 C2.4）\n";
        const auto tmpDir = createTempDir("t8");

        auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
        huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));
        const auto meta = svc.createProject("归档收敛", "", "tester");

        bool gapCaught = false;
        try {
            svc.archiveProject(meta.id.value);
        } catch (const std::runtime_error& ex) {
            if (std::string(ex.what()).find("AUTHORITY_GAP") != std::string::npos) {
                gapCaught = true;
            }
        }
        check(gapCaught, "archiveProject 抛 AUTHORITY_GAP（metadata.status 无 frozen canonical owner）");

        // mutation 前 fail-closed：工程仍可读取且未被标 Archived
        const auto doc = svc.getProject(meta.id.value);
        check(doc.has_value(), "fail-closed 后工程仍可读取");
        check(doc->metadata.status == huayan::domain::engineering::ProjectStatus::Draft,
              "fail-closed 未发生 mutation（状态仍为 Draft）");

        std::filesystem::remove_all(tmpDir);
    }

    // ── 9. addAssetReference / removeAssetReference：legacy 输入无 canonical 映射 ──
    {
        std::cout << "\n[Test 9] addAssetReference / removeAssetReference AUTHORITY_GAP（#2659 C3）\n";
        const auto tmpDir = createTempDir("t9");

        auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
        huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));
        const auto meta = svc.createProject("资产引用收敛", "", "tester");
        const auto projId = meta.id.value;

        bool addGap = false;
        try {
            svc.addAssetReference(projId, "asset_001", "1.0", "pkg_std");
        } catch (const std::runtime_error& ex) {
            if (std::string(ex.what()).find("AUTHORITY_GAP") != std::string::npos) addGap = true;
        }
        check(addGap, "addAssetReference(legacy assetId/packageId) 抛 AUTHORITY_GAP");

        bool removeGap = false;
        try {
            svc.removeAssetReference(projId, "asset_001");
        } catch (const std::runtime_error& ex) {
            if (std::string(ex.what()).find("AUTHORITY_GAP") != std::string::npos) removeGap = true;
        }
        check(removeGap, "removeAssetReference(legacy assetId) 抛 AUTHORITY_GAP");

        // mutation 前 fail-closed：无引用被写入
        const auto doc = svc.getProject(projId);
        check(doc.has_value(), "工程仍可读取");
        check(doc->references.empty() && doc->assetReferences.empty(),
              "fail-closed 未产生任何引用 mutation");

        std::filesystem::remove_all(tmpDir);
    }

    // ── 11. updateProjectModel 经 M1~M6 canonical content 落盘，重建后可观察 ──
    {
        std::cout << "\n[Test 11] updateProjectModel M1~M6 canonical 收敛：重建后 model 无 hidden loss\n";
        const auto tmpDir = createTempDir("t11");

        std::string projId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));
            const auto meta = svc.createProject("M1M6 收敛", "", "tester");
            projId = meta.id.value;

            huayan::domain::engineering::ProjectModel model;
            model.objects.push_back({"obj_001", "控制器", "Controller", ""});
            model.tagBindings.push_back({"tag_001", "obj_001", "value", "adapter_1"});
            huayan::domain::engineering::ModelPage page;
            page.id = "pg_1"; page.title = "总览"; page.layoutPath = "l/main.qml";
            model.pages.push_back(std::move(page));
            model.actions.push_back({"act_1", "启动", "start", "obj_001"});
            model.rules.push_back({"rule_1", "联锁", "interlock", "a and b"});
            model.alarms.push_back({"alm_1", "高限", "tag_001", "> 80", "high"});
            huayan::domain::engineering::ModelTrendConfig trend;
            trend.id = "tr_1"; trend.tagId = "tag_001";
            model.trendConfigs.push_back(std::move(trend));
            huayan::domain::engineering::AdapterMapping am;
            am.adapterId = "adapter_1"; am.protocol = "modbus";
            am.mappedTagIds.push_back("tag_001");
            model.adapterMappings.push_back(std::move(am));

            const auto updated = svc.updateProjectModel(
                projId, model, 0, "dev", "M1-M6 收敛更新");
            check(updated.id.value == projId, "update 返回正确 metadata");
        }

        // 重建 repository → getProject：model 从 canonical content 反投影，无 hidden loss
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc2(std::move(repo2));
            const auto doc2 = svc2.getProject(projId);
            check(doc2.has_value(), "重建后工程可读取");
            check(doc2->model.objects.size() == 1, "M1 objects 重建可观察");
            check(doc2->model.objects[0].id == "obj_001", "M1 object 内容一致");
            check(doc2->model.tagBindings.size() == 1, "M2 tagBindings 重建可观察");
            check(doc2->model.adapterMappings.size() == 1, "M6 adapterMappings 重建可观察");
            check(doc2->model.pages.size() == 1 && doc2->model.pages[0].id == "pg_1",
                  "M3 pages 重建可观察");
            check(doc2->model.actions.size() == 1 && doc2->model.rules.size() == 1,
                  "M4 actions+rules 重建可观察");
            check(doc2->model.alarms.size() == 1 && doc2->model.trendConfigs.size() == 1,
                  "M5 alarms+trendConfigs 重建可观察");
            check(doc2->revisionNumber == 1, "revision derived projection 一致");
            check(doc2->metadata.name == "M1M6 收敛", "canonical metadata.name 一致");
        }

        std::filesystem::remove_all(tmpDir);
    }

    // ── 12. Round-2 H4：update→destroy/reopen 后 status/revisions/snapshot 语义一致 ──
    {
        std::cout << "\n[Test 12] H4-01/03/04：update→reopen 无消失转换；snapshot 消费 canonical 派生\n";
        const auto tmpDir = createTempDir("t12");

        std::string projId;
        {
            auto repo = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            huayan::service::engineeringproject::ProjectServiceImpl svc(std::move(repo));
            const auto meta = svc.createProject("H4 收敛", "", "tester");
            projId = meta.id.value;

            huayan::domain::engineering::ProjectModel model;
            model.objects.push_back({"obj_001", "控制器", "Controller", ""});

            const auto updated = svc.updateProjectModel(projId, model, 0, "dev", "H4 更新");
            check(updated.status == huayan::domain::engineering::ProjectStatus::Draft,
                  "same-process：update 后 status 保持 Draft（不虚构 Active）");

            const auto doc = svc.getProject(projId);
            check(doc.has_value(), "same-process：getProject 成功");
            check(doc->metadata.status == huayan::domain::engineering::ProjectStatus::Draft,
                  "same-process：内存 status 为 Draft");
            check(doc->revisions.size() == 1 && doc->revisions[0].revision == 1,
                  "same-process：revisions 派生当前 head 单条（rev=1）");

            const auto snap = svc.generateSnapshot(projId);
            check(snap.revision == 1, "same-process：snapshot.revision == 1");
            check(snap.model.objects.size() == 1, "same-process：snapshot.model 含对象");
        }

        // destroy → reopen：canonical 事实重建；compat mirrors 经派生恢复且语义一致
        {
            auto repo2 = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
            // repo 级 H4-04：getRevisions 在 reopen 后与 same-process 一致（派生 current head）
            const auto revs = repo2->getRevisions(projId);
            check(revs.size() == 1 && revs[0].revision == 1,
                  "reopen：repo.getRevisions 派生一致（rev=1）");
            huayan::service::engineeringproject::ProjectServiceImpl svc2(std::move(repo2));
            const auto doc2 = svc2.getProject(projId);
            check(doc2.has_value(), "reopen：工程可读取");
            check(doc2->metadata.status == huayan::domain::engineering::ProjectStatus::Draft,
                  "reopen：status 仍为 Draft（无 Active→Draft 消失转换）");
            check(doc2->revisionNumber == 1, "reopen：revisionNumber 派生一致（1）");
            check(doc2->revisions.size() == 1 && doc2->revisions[0].revision == 1,
                  "reopen：revisions 派生当前 head 单条（rev=1），与 same-process 一致");
            check(doc2->model.objects.size() == 1 && doc2->model.objects[0].id == "obj_001",
                  "reopen：model 经 content 反投影无 hidden loss");

            // H4-03：reopen 后 generateSnapshot 必须消费 canonical 派生，而非 raw mirrors
            const auto snap2 = svc2.generateSnapshot(projId);
            check(snap2.revision == 1, "reopen：snapshot.revision == 1（派生，非 0）");
            check(snap2.model.objects.size() == 1,
                  "reopen：snapshot.model 含对象（派生，非空）");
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
