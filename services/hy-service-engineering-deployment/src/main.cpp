#include "DeploymentServiceImpl.h"

#include <huayan/infrastructure/engineering/DeploymentRepository.h>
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
    std::string serviceName{"hy-service-engineering-deployment"};
    std::string deploymentRoot{"/userdata/huayan/deployment"};
    std::string profileRoot{"/userdata/huayan/deployment/profiles"};
    std::string planRoot{"/userdata/huayan/deployment/plans"};
    std::string recordRoot{"/userdata/huayan/deployment/records"};
    std::string instanceRoot{"/userdata/huayan/deployment/instances"};
    std::string tempRoot{"/userdata/huayan/temp/deployment"};
    bool enablePlanHash{true};
    int executionLockTimeoutSec{600};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};

ServiceConfig loadConfig()
{
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig config;
    config.deploymentRoot = provider.get("deployment.deploymentRoot",
        "HUAYAN_DEPLOYMENT_ROOT", config.deploymentRoot);
    config.profileRoot = provider.get("deployment.profileRoot",
        "HUAYAN_DEPLOYMENT_PROFILE_ROOT", config.profileRoot);
    config.planRoot = provider.get("deployment.planRoot",
        "HUAYAN_DEPLOYMENT_PLAN_ROOT", config.planRoot);
    config.recordRoot = provider.get("deployment.recordRoot",
        "HUAYAN_DEPLOYMENT_RECORD_ROOT", config.recordRoot);
    config.instanceRoot = provider.get("deployment.instanceRoot",
        "HUAYAN_DEPLOYMENT_INSTANCE_ROOT", config.instanceRoot);
    config.tempRoot = provider.get("deployment.tempRoot",
        "HUAYAN_DEPLOYMENT_TEMP_ROOT", config.tempRoot);
    config.logLevel = provider.get("deployment.logLevel",
        "HUAYAN_DEPLOYMENT_LOG_LEVEL", config.logLevel);
    return config;
}

void printConfig(const ServiceConfig& config)
{
    std::cout << "serviceName=" << config.serviceName << '\n'
              << "deploymentRoot=" << config.deploymentRoot << '\n'
              << "profileRoot=" << config.profileRoot << '\n'
              << "planRoot=" << config.planRoot << '\n'
              << "recordRoot=" << config.recordRoot << '\n'
              << "instanceRoot=" << config.instanceRoot << '\n'
              << "tempRoot=" << config.tempRoot << '\n'
              << "enablePlanHash=" << (config.enablePlanHash ? "true" : "false") << '\n'
              << "executionLockTimeoutSec=" << config.executionLockTimeoutSec << '\n'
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

        auto repository = std::make_unique<huayan::infrastructure::engineering::DeploymentRepository>(
            std::filesystem::path(config.profileRoot),
            std::filesystem::path(config.planRoot),
            std::filesystem::path(config.recordRoot),
            std::filesystem::path(config.instanceRoot));

        // 空实现 client（生产环境替换为远程调用实现）
        struct StubPackageClient : public huayan::application::engineering::IPackageServiceClient {
            std::optional<huayan::domain::engineering::RuntimePackage> getRuntimePackage(
                std::string_view) const override { return std::nullopt; }
            huayan::domain::engineering::PackageValidationResult validateRuntimePackage(
                std::string_view) const override { return {}; }
        };

        // 默认执行适配器：模拟成功执行
        struct DefaultExecutor : public huayan::application::engineering::IDeploymentExecutor {
            huayan::domain::engineering::DeploymentStepRecord executeStep(
                const huayan::domain::engineering::DeploymentStep&) const override {
                huayan::domain::engineering::DeploymentStepRecord r;
                r.status = "succeeded";
                return r;
            }
        };

        huayan::service::engineeringdeployment::DeploymentServiceImpl service(
            std::move(repository),
            std::make_unique<StubPackageClient>(),
            std::make_unique<DefaultExecutor>());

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
        std::cerr << "hy-service-engineering-deployment failed: " << ex.what() << '\n';
        return 1;
    }
}
