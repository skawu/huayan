#include "ProjectServiceImpl.h"

#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectMetadata.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <cassert>
#include <cstdio>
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

std::filesystem::path createTempDir()
{
    const auto tmp = std::filesystem::temp_directory_path() / "hy_test_engineering_project";
    std::filesystem::create_directories(tmp);
    return tmp;
}

}  // anonymous namespace

int main()
{
    std::cout << "=== test_ProjectService ===\n\n";

    const auto tmpDir = createTempDir();

    // 创建服务实例
    auto repository = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(tmpDir);
    huayan::service::engineeringproject::ProjectServiceImpl service(std::move(repository));

    // ── 1. 创建工程 ──────────────────────────────────────
    {
        std::cout << "[Service] 创建工程\n";

        const auto meta = service.createProject("测试工程", "单元测试创建的工程", "tester");

        check(!meta.id.value.empty(), "工程 ID 非空");
        check(meta.name == "测试工程", "工程名称正确");
        check(meta.description == "单元测试创建的工程", "工程描述正确");
        check(meta.status == huayan::domain::engineering::ProjectStatus::Draft, "状态为 Draft");
        check(meta.createdBy == "tester", "创建人正确");
        check(meta.createdAt > 0, "创建时间非零");
    }

    // ── 2. 获取工程列表 ──────────────────────────────────
    {
        std::cout << "\n[Service] 工程列表\n";

        const auto projects = service.listProjects();
        check(!projects.empty(), "至少有一个工程");
        check(projects.size() >= 1, "工程数量 >= 1");
    }

    // ── 3. 创建第二个工程 ────────────────────────────────
    {
        std::cout << "\n[Service] 创建第二个工程\n";

        const auto meta2 = service.createProject("工程二", "第二个测试工程", "tester");
        const auto projects = service.listProjects();
        check(projects.size() >= 2, "工程数量 >= 2");
        check(meta2.name == "工程二", "第二个工程名称正确");
    }

    // ── 4. 更新模型 ──────────────────────────────────────
    {
        std::cout << "\n[Service] 更新模型\n";

        const auto projects = service.listProjects();
        const auto& firstProj = projects[0];

        huayan::domain::engineering::ProjectModel model;
        model.objects.push_back({
            .id = "obj_001",
            .name = "主控制器",
            .type = "Controller",
            .parentId = "",
        });

        const auto updatedMeta = service.updateProjectModel(
            firstProj.id.value, model, "dev", "添加主控制器");

        check(updatedMeta.status == huayan::domain::engineering::ProjectStatus::Active, "更新后状态为 Active");
        check(!updatedMeta.updatedBy.empty(), "更新人非空");
    }

    // ── 5. 获取工程详请 ──────────────────────────────────
    {
        std::cout << "\n[Service] 获取工程详情\n";

        const auto projects = service.listProjects();
        const auto doc = service.getProject(projects[0].id.value);
        check(doc.has_value(), "工程文档存在");
        check(doc->model.objects.size() == 1, "模型包含 1 个对象");
        check(doc->model.objects[0].name == "主控制器", "对象名称正确");
    }

    // ── 6. 校验工程 ──────────────────────────────────────
    {
        std::cout << "\n[Service] 校验工程\n";

        const auto projects = service.listProjects();
        const auto validation = service.validateProject(projects[0].id.value);

        check(validation.projectId == projects[0].id.value, "校验结果指向正确工程");
        // 新建工程没有阻断项，只有警告（未添加对象——但我们已添加了一个对象）
        // 现在有一个对象，所以 warnings 可能为 0
        check(validation.blockers.empty(), "无阻断项");
    }

    // ── 7. 添加资产引用 ──────────────────────────────────
    {
        std::cout << "\n[Service] 资产引用\n";

        const auto projects = service.listProjects();
        const bool added = service.addAssetReference(
            projects[0].id.value, "asset_template_001", "1.0.0", "pkg_standard");

        check(added, "添加资产引用成功");

        const auto doc = service.getProject(projects[0].id.value);
        check(doc.has_value(), "工程文档存在");
        check(doc->assetReferences.size() == 1, "有一条资产引用");
        check(doc->assetReferences[0].assetId == "asset_template_001", "引用资产 ID 正确");

        // 移除引用
        const bool removed = service.removeAssetReference(
            projects[0].id.value, "asset_template_001");
        check(removed, "移除资产引用成功");
    }

    // ── 8. 生成快照 ──────────────────────────────────────
    {
        std::cout << "\n[Service] 生成快照\n";

        const auto projects = service.listProjects();
        // 快照前先确保模型有效
        service.validateProject(projects[0].id.value);

        try {
            const auto snapshot = service.generateSnapshot(projects[0].id.value);
            check(!snapshot.snapshotId.empty(), "快照 ID 非空");
            check(snapshot.projectId == projects[0].id.value, "快照绑定正确工程");
            check(snapshot.createdAt > 0, "快照时间非零");

            // 通过 ID 获取快照
            const auto fetched = service.getSnapshot(snapshot.snapshotId);
            check(fetched.has_value(), "通过快照 ID 可获取");
            check(fetched->snapshotId == snapshot.snapshotId, "快照 ID 一致");

        } catch (const std::exception& ex) {
            check(false, ex.what());
        }
    }

    // ── 9. 归档工程 ──────────────────────────────────────
    {
        std::cout << "\n[Service] 归档工程\n";

        const auto projects = service.listProjects();
        const auto archived = service.archiveProject(projects[0].id.value);

        check(archived.status == huayan::domain::engineering::ProjectStatus::Archived, "工程已归档");
    }

    // ── 10. 边界情况 ─────────────────────────────────────
    {
        std::cout << "\n[Service] 边界情况\n";

        const auto notFound = service.getProject("nonexistent");
        check(!notFound.has_value(), "不存在的工程返回 nullopt");
    }

    // ── 清理 ─────────────────────────────────────────────
    std::filesystem::remove_all(tmpDir);

    // ── 统计 ─────────────────────────────────────────────
    std::cout << "\n=== 测试结果: " << passCount << " / " << testCount << " 通过 ===\n";
    return (passCount == testCount) ? 0 : 1;
}
