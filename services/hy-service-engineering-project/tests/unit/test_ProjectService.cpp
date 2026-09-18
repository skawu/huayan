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
        // 显式 flush：进程若在任何断言之后异常退出/挂起，输出不会滞留在缓冲区，
        // 从而可以精确定位挂起点（此前定位受阻正是因为换行不 flush）。
        std::cout << "  ✓ " << name << std::endl;
    } else {
        std::cout << "  ✗ " << name << std::endl;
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

    // ── 11. #2663 C1/C2：generic get/reopen 保持可用，fail-closed 只在 Snapshot 边界 ──
    //
    // 说明（上一次尝试"挂起"的真因）：所有可能抛出的调用都必须包在 try/catch 内。
    // 未捕获异常会触发 std::terminate → Windows 错误报告对话框，在无值守但带桌面
    // 的会话里表现为"挂起"（直到 CTest 超时），并非死锁。本测试因此逐调用捕获，
    // 并对进度输出显式 flush，保证任何失败都可诊断。
    {
        std::cout << "\n[Test 11] #2663：get/reopen 可用 + snapshot-only AUTHORITY_GAP\n"
                  << std::flush;

        const std::string projId = "3f2504e0-4f89-41d3-9a0c-0305e82c3301";
        const std::string revId  = "4f2504e0-4f89-41d3-9a0c-0305e82c3302";
        const std::string targetId = "5f2504e0-4f89-41d3-9a0c-0305e82c3303";

        auto makeDoc = [&](const std::string& targetKind) {
            huayan::domain::engineering::ProjectDocument doc;
            doc.metadata.id.value = projId;
            doc.metadata.name = "#2663 工程";
            doc.metadata.createdBy = "tester";
            doc.schemaVersion = "1.0.0";
            doc.revision.sequence = 1;
            doc.revision.revisionId.value = revId;
            // content 必须由产品编码器（saveProjectModel → encodeModelToContent）
            // 生成：手填 JSON / 空 content 会让 derive 路径解析到非规范 slot 形态。
            // 因此本测试在 createProject 之后通过公开 API saveProjectModel 落 content。

            huayan::domain::engineering::ReferenceSpec r;
            r.scope = huayan::domain::engineering::ReferenceScope::External;
            r.requirement = huayan::domain::engineering::ReferenceRequirement::Required;
            r.targetKind = targetKind;
            r.targetIdentity.value = targetId;
            r.versionRequirement.kind =
                huayan::domain::engineering::VersionRequirementKind::Exact;
            r.versionRequirement.exactVersion = "1.2.3";
            doc.references.push_back(std::move(r));
            return doc;
        };

        /// 通过公开产品 API 落 content（内部走 encodeModelToContent 生成规范
        /// 12-slot content）。手填 JSON 或空 content 会让 derive 路径解析到
        /// 非规范形态，因此这里复用与既有测试相同的产品入口。
        auto seedContent = [&](huayan::infrastructure::engineering::ProjectRepository& r) {
            huayan::domain::engineering::ProjectModel model;
            model.objects.push_back({"obj_001", "泵", "Pump", ""});
            r.saveProjectModel(projId, model, 0, "dev", "初始化 content");
        };

        /// 返回 true 表示抛出了含 marker 的异常；捕获一切异常，绝不向外传播。
        auto threwWith = [](const std::function<void()>& fn,
                            const char* marker) -> bool {
            try {
                fn();
            } catch (const std::exception& ex) {
                return std::string(ex.what()).find(marker) != std::string::npos;
            } catch (...) {
                return false;
            }
            return false;
        };

        try {
        // (1)+(2) EXTERNAL 非资产引用（template）：get/reopen PASS，snapshot GAP
        {
            const auto tmpDir = createTempDir("t11a");
            std::filesystem::create_directories(tmpDir);
            {
                huayan::infrastructure::engineering::ProjectRepository repo(tmpDir);
                repo.createProject(makeDoc("template"));
                seedContent(repo);

                bool getOk = false;
                try {
                    getOk = repo.getProject(projId).has_value();
                } catch (...) {
                    getOk = false;
                }
                check(getOk, "非资产 EXTERNAL 引用：getProject 仍然可用（不再 fail-closed）");

                check(threwWith([&] { repo.generateSnapshot(projId); },
                                "AUTHORITY_GAP"),
                      "非资产 EXTERNAL 引用：generateSnapshot 抛 AUTHORITY_GAP");
            }
            // reopen 后重复验证：证明非内存态偶然而已
            {
                huayan::infrastructure::engineering::ProjectRepository repo2(tmpDir);
                bool reopenOk = false;
                try {
                    reopenOk = repo2.getProject(projId).has_value();
                } catch (...) {
                    reopenOk = false;
                }
                check(reopenOk, "非资产 EXTERNAL 引用：reopen 后 getProject 可用");
                check(threwWith([&] { repo2.generateSnapshot(projId); },
                                "AUTHORITY_GAP"),
                      "非资产 EXTERNAL 引用：reopen 后 snapshot 仍 AUTHORITY_GAP");
            }
            std::filesystem::remove_all(tmpDir);
        }

        // (3)+(4) asset-package 引用（packageId 无 frozen owner）：get PASS，snapshot GAP
        {
            const auto tmpDir = createTempDir("t11b");
            std::filesystem::create_directories(tmpDir);
            {
                huayan::infrastructure::engineering::ProjectRepository repo(tmpDir);
                auto doc = makeDoc("asset-package");
                doc.references[0].dependencyRef = "dep-graph-key";  // 非 packageId
                repo.createProject(doc);
                seedContent(repo);

                bool getOk = false;
                try {
                    getOk = repo.getProject(projId).has_value();
                } catch (...) {
                    getOk = false;
                }
                check(getOk, "asset-package 引用：getProject 可用");

                const bool gap = threwWith(
                    [&] { repo.generateSnapshot(projId); }, "AUTHORITY_GAP");
                check(gap, "asset-package 引用：snapshot 抛 AUTHORITY_GAP（不推断 packageId）");
            }
            {
                huayan::infrastructure::engineering::ProjectRepository repo2(tmpDir);
                bool reopenOk = false;
                try {
                    reopenOk = repo2.getProject(projId).has_value();
                } catch (...) {
                    reopenOk = false;
                }
                check(reopenOk, "asset-package 引用：reopen 后 getProject 可用");
            }
            std::filesystem::remove_all(tmpDir);
        }

        // (5) references-empty：update → reopen → snapshot 全 PASS
        {
            const auto tmpDir = createTempDir("t11c");
            std::filesystem::create_directories(tmpDir);
            {
                huayan::infrastructure::engineering::ProjectRepository repo(tmpDir);
                auto doc = makeDoc("template");
                doc.references.clear();
                repo.createProject(doc);
                seedContent(repo);

                const auto snap = repo.generateSnapshot(projId);
                check(!snap.snapshotId.empty(), "references 空：snapshot 生成成功");
                check(snap.revision == 1, "references 空：snapshot.revision == 1");
                check(snap.assetReferences.empty(),
                      "references 空：assetReferences 派生为空（不虚构）");
            }
            {
                huayan::infrastructure::engineering::ProjectRepository repo2(tmpDir);
                bool ok = false;
                try {
                    const auto loaded = repo2.getProject(projId);
                    ok = loaded.has_value() && loaded->revisionNumber == 1;
                } catch (...) {
                    ok = false;
                }
                check(ok, "references 空：reopen 后 revisionNumber 派生为 1（H4-03 证据保留）");
            }
            std::filesystem::remove_all(tmpDir);
        }

        // (6) H4-01 / H4-04 / M1~M6 仍 PASS（带 EXTERNAL 引用时也不回归）
        {
            const auto tmpDir = createTempDir("t11d");
            std::filesystem::create_directories(tmpDir);
            huayan::infrastructure::engineering::ProjectRepository repo(tmpDir);
            repo.createProject(makeDoc("template"));
            seedContent(repo);

            bool ok1 = false, ok2 = false, ok3 = false;
            try {
                const auto loaded = repo.getProject(projId);
                ok1 = loaded.has_value()
                    && loaded->metadata.status
                           == huayan::domain::engineering::ProjectStatus::Draft;
                ok2 = loaded.has_value() && loaded->revisions.size() == 1
                    && loaded->revisions[0].revision == 1;
                ok3 = loaded.has_value() && !loaded->model.objects.empty();
            } catch (...) {
                // 保持 false，下面 check 会如实报告
            }
            check(ok1, "H4-01：status 保持 Draft（不虚构 Active）");
            check(ok2, "H4-04：revisions 派生为当前 head 单条（rev=1）");
            check(ok3, "M1~M6：model 由 content 派生（objects 非空）");
            std::filesystem::remove_all(tmpDir);
        }
        } catch (const std::exception& ex) {
            std::cout << "  ✗ Test 11 未捕获异常: " << ex.what() << std::endl;
            check(false, "Test 11 全部调用均在 try/catch 内（无未捕获异常）");
        } catch (...) {
            std::cout << "  ✗ Test 11 未捕获异常（未知类型）" << std::endl;
            check(false, "Test 11 全部调用均在 try/catch 内（无未捕获异常）");
        }

        std::cout << std::flush;
    }

    // ── 统计 ──────────────────────────────────────────────
    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
