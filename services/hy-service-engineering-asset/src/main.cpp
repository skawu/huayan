#include "AssetServiceImpl.h"

#include <huayan/infrastructure/engineering/AssetRepository.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <csignal>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace {

std::atomic_bool g_running{true};

void handleSignal(int)
{
    g_running = false;
}

std::string envOrDefault(const char* name, const std::string& fallback)
{
    const char* value = std::getenv(name);
    if (value == nullptr || *value == '\0') {
        return fallback;
    }
    return value;
}

struct ServiceConfig {
    std::string serviceName{"hy-service-engineering-asset"};
    std::string storageRoot{"/userdata/huayan/assets"};
    std::string packageRoot{"/userdata/huayan/assets/packages"};
    std::string tempRoot{"/userdata/huayan/temp/asset"};
    int maxPackageSizeMb{512};
    bool enablePackageChecksum{true};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};

ServiceConfig loadConfig()
{
    ServiceConfig config;
    config.storageRoot = envOrDefault("HUAYAN_ASSET_STORAGE_ROOT", config.storageRoot);
    config.packageRoot = envOrDefault("HUAYAN_ASSET_PACKAGE_ROOT", config.packageRoot);
    config.tempRoot = envOrDefault("HUAYAN_ASSET_TEMP_ROOT", config.tempRoot);
    config.logLevel = envOrDefault("HUAYAN_ASSET_LOG_LEVEL", config.logLevel);
    return config;
}

void printConfig(const ServiceConfig& config)
{
    std::cout << "serviceName=" << config.serviceName << '\n'
              << "storageRoot=" << config.storageRoot << '\n'
              << "packageRoot=" << config.packageRoot << '\n'
              << "tempRoot=" << config.tempRoot << '\n'
              << "maxPackageSizeMb=" << config.maxPackageSizeMb << '\n'
              << "enablePackageChecksum=" << (config.enablePackageChecksum ? "true" : "false") << '\n'
              << "healthCheckEnabled=" << (config.healthCheckEnabled ? "true" : "false") << '\n'
              << "logLevel=" << config.logLevel << '\n';
}

}  // namespace

int main(int argc, char** argv)
{
    bool healthCheck = false;
    bool printConfigOnly = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg{argv[i]};
        if (arg == "--health-check") {
            healthCheck = true;
        } else if (arg == "--print-config") {
            printConfigOnly = true;
        }
    }

    try {
        const auto config = loadConfig();
        if (printConfigOnly) {
            printConfig(config);
            return 0;
        }

        auto repository = std::make_unique<huayan::infrastructure::engineering::AssetRepository>(
            std::filesystem::path(config.storageRoot));
        huayan::service::engineeringasset::AssetServiceImpl service(std::move(repository));

        if (healthCheck) {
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
        std::cerr << "hy-service-engineering-asset failed: " << ex.what() << '\n';
        return 1;
    }
}
