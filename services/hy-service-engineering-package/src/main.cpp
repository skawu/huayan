#include "PackageServiceImpl.h"

#include <huayan/infrastructure/engineering/PackageRepository.h>
#include <huayan/foundation/config/ServiceConfig.h>

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace {

std::atomic_bool g_running{true};

void handleSignal(int) { g_running = false; }

struct ServiceConfig {
    std::string serviceName{"hy-service-engineering-package"};
    std::string packageRoot{"/userdata/huayan/packages"};
    std::string exportRoot{"/userdata/huayan/packages/exports"};
    std::string tempRoot{"/userdata/huayan/temp/package"};
    bool enableContentHash{true};
    int maxPackageSizeMb{1024};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};

ServiceConfig loadConfig()
{
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig config;
    config.packageRoot = provider.get("package.packageRoot",
        "HUAYAN_PACKAGE_ROOT", config.packageRoot);
    config.exportRoot = provider.get("package.exportRoot",
        "HUAYAN_PACKAGE_EXPORT_ROOT", config.exportRoot);
    config.tempRoot = provider.get("package.tempRoot",
        "HUAYAN_PACKAGE_TEMP_ROOT", config.tempRoot);
    config.logLevel = provider.get("package.logLevel",
        "HUAYAN_PACKAGE_LOG_LEVEL", config.logLevel);
    return config;
}

void printConfig(const ServiceConfig& config)
{
    std::cout << "serviceName=" << config.serviceName << '\n'
              << "packageRoot=" << config.packageRoot << '\n'
              << "exportRoot=" << config.exportRoot << '\n'
              << "tempRoot=" << config.tempRoot << '\n'
              << "enableContentHash=" << (config.enableContentHash ? "true" : "false") << '\n'
              << "maxPackageSizeMb=" << config.maxPackageSizeMb << '\n'
              << "healthCheckEnabled=" << (config.healthCheckEnabled ? "true" : "false") << '\n'
              << "logLevel=" << config.logLevel << '\n';
}

}  // namespace

int main(int argc, char** argv)
{
    using huayan::foundation::config::parseServiceCli;
    const auto cli = parseServiceCli(argc, argv);

    try {
        const auto config = loadConfig();
        if (cli.printConfig) {
            printConfig(config);
            return 0;
        }

        auto repository = std::make_unique<huayan::infrastructure::engineering::PackageRepository>(
            std::filesystem::path(config.packageRoot),
            std::filesystem::path(config.exportRoot));

        // 创建空实现 client（生产环境会替换为真实远程调用实现）
        struct StubProjectClient : public huayan::application::engineering::IProjectServiceClient {
            huayan::domain::engineering::ProjectSnapshot getSnapshot(std::string_view) const override {
                return {};
            }
            huayan::domain::engineering::ModelValidationResult validateProject(std::string_view) const override {
                return {};
            }
        };
        struct StubAssetClient : public huayan::application::engineering::IAssetServiceClient {
            std::optional<huayan::domain::engineering::EngineeringAsset> getAsset(std::string_view) const override {
                return std::nullopt;
            }
            std::optional<huayan::domain::engineering::AssetPackage> getAssetPackage(std::string_view) const override {
                return std::nullopt;
            }
            huayan::domain::engineering::AssetPackageValidationResult validateAssetPackage(std::string_view) const override {
                return {};
            }
        };

        huayan::service::engineeringpackage::PackageServiceImpl service(
            std::move(repository),
            std::make_unique<StubProjectClient>(),
            std::make_unique<StubAssetClient>());

        if (cli.healthCheck) {
            std::cout << config.serviceName << " health=ready\n";
            return 0;
        }

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);

        std::cout << config.serviceName << " status=ready\n";
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        std::cout << config.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-engineering-package failed: " << ex.what() << '\n';
        return 1;
    }
}
