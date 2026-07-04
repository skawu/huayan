#include "ReleaseServiceImpl.h"

#include <huayan/infrastructure/engineering/ReleaseRepository.h>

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

std::string envOrDefault(const char* name, const std::string& fallback)
{
    const char* value = std::getenv(name);
    return (value && *value) ? value : fallback;
}

struct ServiceConfig {
    std::string serviceName{"hy-service-engineering-release"};
    std::string ticketRoot{"/userdata/huayan/release/tickets"};
    std::string batchRoot{"/userdata/huayan/release/batches"};
    std::string executionRoot{"/userdata/huayan/release/executions"};
    std::string logLevel{"info"};
};

ServiceConfig loadConfig()
{
    ServiceConfig config;
    config.ticketRoot = envOrDefault("HUAYAN_RELEASE_TICKET_ROOT", config.ticketRoot);
    config.batchRoot = envOrDefault("HUAYAN_RELEASE_BATCH_ROOT", config.batchRoot);
    config.executionRoot = envOrDefault("HUAYAN_RELEASE_EXECUTION_ROOT", config.executionRoot);
    config.logLevel = envOrDefault("HUAYAN_RELEASE_LOG_LEVEL", config.logLevel);
    return config;
}

void printConfig(const ServiceConfig& config)
{
    std::cout << "serviceName=" << config.serviceName << '\n'
              << "ticketRoot=" << config.ticketRoot << '\n'
              << "batchRoot=" << config.batchRoot << '\n'
              << "executionRoot=" << config.executionRoot << '\n'
              << "logLevel=" << config.logLevel << '\n';
}

}  // namespace

int main(int argc, char** argv)
{
    bool healthCheck = false;
    bool printConfigOnly = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg{argv[i]};
        if (arg == "--health-check") healthCheck = true;
        else if (arg == "--print-config") printConfigOnly = true;
    }

    try {
        const auto config = loadConfig();
        if (printConfigOnly) {
            printConfig(config);
            return 0;
        }

        auto repository = std::make_unique<huayan::infrastructure::engineering::ReleaseRepository>(
            std::filesystem::path(config.ticketRoot),
            std::filesystem::path(config.batchRoot),
            std::filesystem::path(config.executionRoot));

        huayan::service::engineeringrelease::ReleaseServiceImpl service(
            std::move(repository));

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
        std::cerr << "hy-service-engineering-release failed: " << ex.what() << '\n';
        return 1;
    }
}
