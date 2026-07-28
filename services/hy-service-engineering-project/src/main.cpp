#include <huayan/application/Module.h>
#include <huayan/application/engineering/Module.h>
#include <huayan/domain/Module.h>
#include <huayan/domain/engineering/Module.h>
#include <huayan/foundation/Module.h>
#include <huayan/infrastructure/Module.h>
#include <huayan/infrastructure/engineering/Module.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include "ProjectServiceImpl.h"
#include "schema_wiring.h"

#include <huayan/foundation/config/ServiceConfig.h>

#include <csignal>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>

namespace {

volatile std::sig_atomic_t g_shutdown = 0;

void signalHandler(int)
{
    g_shutdown = 1;
}

void printBanner()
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

int main(int argc, char* argv[])
{
    using huayan::foundation::config::parseServiceCli;
    using huayan::foundation::config::ServiceConfigProvider;
    const auto cli = parseServiceCli(argc, argv);

    // ── 加载配置 ──────────────────────────────────────────
    // 环境变量为主，可选 HUAYAN_CONFIG_FILE JSON 覆盖（支持 ${ENV} 展开）。
    ServiceConfigProvider provider;
    const auto storageRoot = provider.get(
        "storageRoot", "HY_PROJECT_STORAGE_ROOT", "/userdata/huayan/projects");
    const auto snapshotRoot = provider.get(
        "snapshotRoot", "HY_SNAPSHOT_OUTPUT_ROOT", "/userdata/huayan/snapshots");

    if (cli.printConfig) {
        std::cout << "serviceName=hy-service-engineering-project\n"
                  << "storageRoot=" << storageRoot << "\n"
                  << "snapshotRoot=" << snapshotRoot << "\n"
                  << "logLevel=info\n"
                  << "healthCheckEnabled=true\n";
        return 0;
    }

    // ── 初始化 ────────────────────────────────────────────
    try {
        printBanner();
        huayan::service::engineeringproject::runSchemaWiringSelfCheck();
        std::cout << "[config] 工程存储目录: " << storageRoot << '\n';
        std::cout << "[config] 快照输出目录: " << snapshotRoot << '\n';

        auto repository = std::make_unique<huayan::infrastructure::engineering::ProjectRepository>(
            std::filesystem::path(storageRoot));

        using namespace huayan::service::engineeringproject;
        auto service = std::make_unique<ProjectServiceImpl>(std::move(repository));

        std::cout << "[status] Ready — 服务已就绪\n" << std::endl;

        // ── health-check 模式 ─────────────────────────────
        if (cli.healthCheck) {
            std::cout << "[health] OK\n";
            return 0;
        }

        // ── 注册信号处理 ──────────────────────────────────
        std::signal(SIGINT, signalHandler);
        std::signal(SIGTERM, signalHandler);

        // ── 主循环 ────────────────────────────────────────
        std::cout << "[status] Running — 按 Ctrl+C 停止服务\n" << std::endl;

        while (!g_shutdown) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }

        std::cout << "\n[status] Stopped — 服务已停止\n";

    } catch (const std::exception& ex) {
        std::cerr << "[error] 服务启动失败: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
