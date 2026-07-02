#include <huayan/application/Module.h>
#include <huayan/application/engineering/Module.h>
#include <huayan/domain/Module.h>
#include <huayan/domain/engineering/Module.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/domain/engineering/ProjectMetadata.h>
#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/foundation/Module.h>
#include <huayan/infrastructure/Module.h>
#include <huayan/infrastructure/engineering/Module.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include "ProjectServiceImpl.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

namespace {

/// 从环境变量读取配置，带默认值
std::string getEnvOrDefault(std::string_view key, std::string_view defaultVal)
{
    const char* val = std::getenv(key.data());
    return val ? std::string(val) : std::string(defaultVal);
}

/// 优雅输出服务状态
void printServiceInfo()
{
    std::cout << "\n"
              << "╔══════════════════════════════════════════════════╗\n"
              << "║       hy-service-engineering-project             ║\n"
              << "╠══════════════════════════════════════════════════╣\n"
              << "║  状态: Starting                                  ║\n"
              << "║  框架层: " << huayan::foundation::moduleName << "        ║\n"
              << "║  领域层: " << huayan::domain::moduleName << "              ║\n"
              << "║  应用层: " << huayan::application::moduleName << "        ║\n"
              << "║  Engineering 域: " << huayan::domain::engineering::moduleName << "  ║\n"
              << "║  基础设施层: " << huayan::infrastructure::engineering::moduleName << "\n"
              << "╚══════════════════════════════════════════════════╝\n"
              << std::endl;
}

}  // anonymous namespace

int main()
{
    printServiceInfo();

    // ── 1. 加载配置 ──────────────────────────────────────
    const auto storageRoot = getEnvOrDefault(
        "HY_PROJECT_STORAGE_ROOT",
        "/userdata/huayan/projects");

    const auto snapshotRoot = getEnvOrDefault(
        "HY_SNAPSHOT_OUTPUT_ROOT",
        "/userdata/huayan/snapshots");

    std::cout << "[config] 工程存储目录: " << storageRoot << '\n';
    std::cout << "[config] 快照输出目录: " << snapshotRoot << '\n';

    // ── 2. 初始化基础设施 ────────────────────────────────
    auto repository = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(
        std::filesystem::path(storageRoot));

    // ── 3. 初始化业务服务 ────────────────────────────────
    using namespace huayan::service::engineeringproject;
    auto service = std::make_unique<ProjectServiceImpl>(std::move(repository));

    // ── 4. 系统就绪 ──────────────────────────────────────
    std::cout << "[status] Ready — 服务已就绪，可接受请求\n" << std::endl;

    // ── 5. 演示：创建示范工程 ────────────────────────────
    try {
        const auto meta = service->createProject(
            "示范工程",
            "用于验证工程模型服务基本功能的示例工程",
            "system");

        std::cout << "[demo] 工程已创建:\n"
                  << "       ID: " << meta.id.value << '\n'
                  << "       名称: " << meta.name << '\n'
                  << "       状态: " << huayan::domain::engineering::toString(meta.status) << '\n'
                  << "       版本: " << meta.version << '\n';

        // 添加一个简单的模型对象
        huayan::domain::engineering::ProjectModel model;
        model.objects.push_back({
            .id = "obj_001",
            .name = "主控制器",
            .type = "Controller",
            .parentId = "",
        });

        const auto updatedMeta = service->updateProjectModel(
            meta.id.value, model, "system", "添加主控制器对象");

        std::cout << "[demo] 模型已保存，修订号: " << updatedMeta.id.value << '\n';

        // 校验工程
        const auto validation = service->validateProject(meta.id.value);
        std::cout << "[demo] 校验结果: " << validation.summary << '\n';

        // 生成快照
        const auto snapshot = service->generateSnapshot(meta.id.value);
        std::cout << "[demo] 快照已生成: " << snapshot.snapshotId << '\n';

    } catch (const std::exception& ex) {
        std::cerr << "[error] 初始化演示失败: " << ex.what() << '\n';
        return 1;
    }

    // ── 6. 正常运行 ──────────────────────────────────────
    std::cout << "[status] Running — 进入主循环（V1.0 暂用阻塞等待代替）\n";
    std::cout << "[status] 按 Ctrl+C 停止服务\n" << std::endl;

    // V1.0 简易实现：用阻塞等待模拟服务主循环
    // 后续版本替换为 gRPC server / HTTP server 事件循环
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "exit" || line == "quit") {
            break;
        }
        if (line == "status") {
            std::cout << "[status] Running\n";
        } else if (line == "list") {
            const auto projects = service->listProjects();
            std::cout << "[list] 共 " << projects.size() << " 个工程:\n";
            for (const auto& p : projects) {
                std::cout << "  - " << p.id.value << " | " << p.name
                          << " | " << huayan::domain::engineering::toString(p.status) << '\n';
            }
        } else if (!line.empty()) {
            std::cout << "[info] 未知命令: " << line
                      << " (支持: exit, status, list)\n";
        }
    }

    std::cout << "[status] Stopped — 服务已停止\n";
    return 0;
}
