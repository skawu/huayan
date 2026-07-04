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
    std::string releaseRoot{"/userdata/huayan/release"};
    std::string ticketRoot{"/userdata/huayan/release/tickets"};
    std::string approvalRoot{"/userdata/huayan/release/approvals"};
    std::string batchRoot{"/userdata/huayan/release/batches"};
    std::string executionRoot{"/userdata/huayan/release/executions"};
    std::string archiveRoot{"/userdata/huayan/release/archives"};
    std::string tempRoot{"/userdata/huayan/temp/release"};
    bool approvalRequired{true};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};

ServiceConfig loadConfig()
{
    ServiceConfig config;
    config.releaseRoot = envOrDefault("HUAYAN_RELEASE_ROOT", config.releaseRoot);
    config.ticketRoot = envOrDefault("HUAYAN_RELEASE_TICKET_ROOT", config.ticketRoot);
    config.approvalRoot = envOrDefault("HUAYAN_RELEASE_APPROVAL_ROOT", config.approvalRoot);
    config.batchRoot = envOrDefault("HUAYAN_RELEASE_BATCH_ROOT", config.batchRoot);
    config.executionRoot = envOrDefault("HUAYAN_RELEASE_EXECUTION_ROOT", config.executionRoot);
    config.archiveRoot = envOrDefault("HUAYAN_RELEASE_ARCHIVE_ROOT", config.archiveRoot);
    config.tempRoot = envOrDefault("HUAYAN_RELEASE_TEMP_ROOT", config.tempRoot);
    config.logLevel = envOrDefault("HUAYAN_RELEASE_LOG_LEVEL", config.logLevel);
    return config;
}

void printConfig(const ServiceConfig& config)
{
    std::cout << "serviceName=" << config.serviceName << '\n'
              << "releaseRoot=" << config.releaseRoot << '\n'
              << "ticketRoot=" << config.ticketRoot << '\n'
              << "approvalRoot=" << config.approvalRoot << '\n'
              << "batchRoot=" << config.batchRoot << '\n'
              << "executionRoot=" << config.executionRoot << '\n'
              << "archiveRoot=" << config.archiveRoot << '\n'
              << "tempRoot=" << config.tempRoot << '\n'
              << "approvalRequired=" << (config.approvalRequired ? "true" : "false") << '\n'
              << "healthCheckEnabled=" << (config.healthCheckEnabled ? "true" : "false") << '\n'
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
            std::filesystem::path(config.executionRoot),
            std::filesystem::path(config.archiveRoot),
            std::filesystem::path(config.approvalRoot));

        struct StubPackageClient : public huayan::application::engineering::IPackageServiceClient {
            std::optional<huayan::domain::engineering::RuntimePackage> getRuntimePackage(
                std::string_view) const override { return std::nullopt; }
            huayan::domain::engineering::PackageValidationResult validateRuntimePackage(
                std::string_view) const override { return {}; }
        };

        struct StubDeploymentClient : public huayan::application::engineering::IDeploymentServiceClient {
            std::optional<huayan::domain::engineering::DeploymentProfile> getDeploymentProfile(
                std::string_view) const override { return std::nullopt; }
            huayan::domain::engineering::DeploymentPlan createDeploymentPlan(
                std::string_view, std::string_view,
                const std::vector<huayan::domain::engineering::DeploymentTargetRef>&,
                std::string_view) const override {
                huayan::domain::engineering::DeploymentPlan p; p.planId = "stub-plan"; p.status = "ready"; return p;
            }
            huayan::domain::engineering::DeploymentRecord executeDeploymentPlan(
                std::string_view, std::string_view,
                std::string_view) const override {
                huayan::domain::engineering::DeploymentRecord r; r.deploymentId = "stub-deploy"; r.status = "succeeded"; return r;
            }
            std::optional<huayan::domain::engineering::DeploymentRecord> getDeploymentRecord(
                std::string_view) const override { return std::nullopt; }
        };

        huayan::service::engineeringrelease::ReleaseServiceImpl service(
            std::move(repository),
            std::make_unique<StubPackageClient>(),
            std::make_unique<StubDeploymentClient>());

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
