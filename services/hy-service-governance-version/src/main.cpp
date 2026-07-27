#include "VersionServiceImpl.h"

#include <huayan/infrastructure/governance/VersionRepository.h>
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
    std::string serviceName{"hy-service-governance-version"};
    std::string versionRoot{"/userdata/huayan/governance/version"};
    std::string recordRoot{"/userdata/huayan/governance/version/records"};
    std::string constraintRoot{"/userdata/huayan/governance/version/constraints"};
    std::string ruleRoot{"/userdata/huayan/governance/version/rules"};
    std::string matrixRoot{"/userdata/huayan/governance/version/matrices"};
    std::string auditRoot{"/userdata/huayan/governance/version/audits"};
    std::string archiveRoot{"/userdata/huayan/governance/version/archives"};
    std::string tempRoot{"/userdata/huayan/temp/governance-version"};
    std::string defaultUnknownCompatibility{"blocked"};
    bool enableCompatibilityAudit{true};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};

ServiceConfig loadConfig() {
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig config;
    config.versionRoot = provider.get("version.versionRoot",
        "HUAYAN_VERSION_ROOT", config.versionRoot);
    config.recordRoot = provider.get("version.recordRoot",
        "HUAYAN_VERSION_RECORD_ROOT", config.recordRoot);
    config.constraintRoot = provider.get("version.constraintRoot",
        "HUAYAN_VERSION_CONSTRAINT_ROOT", config.constraintRoot);
    config.ruleRoot = provider.get("version.ruleRoot",
        "HUAYAN_VERSION_RULE_ROOT", config.ruleRoot);
    config.matrixRoot = provider.get("version.matrixRoot",
        "HUAYAN_VERSION_MATRIX_ROOT", config.matrixRoot);
    config.auditRoot = provider.get("version.auditRoot",
        "HUAYAN_VERSION_AUDIT_ROOT", config.auditRoot);
    config.archiveRoot = provider.get("version.archiveRoot",
        "HUAYAN_VERSION_ARCHIVE_ROOT", config.archiveRoot);
    config.tempRoot = provider.get("version.tempRoot",
        "HUAYAN_VERSION_TEMP_ROOT", config.tempRoot);
    config.logLevel = provider.get("version.logLevel",
        "HUAYAN_VERSION_LOG_LEVEL", config.logLevel);
    return config;
}

void printConfig(const ServiceConfig& config) {
    std::cout << "serviceName=" << config.serviceName << '\n'
              << "versionRoot=" << config.versionRoot << '\n'
              << "recordRoot=" << config.recordRoot << '\n'
              << "constraintRoot=" << config.constraintRoot << '\n'
              << "ruleRoot=" << config.ruleRoot << '\n'
              << "matrixRoot=" << config.matrixRoot << '\n'
              << "auditRoot=" << config.auditRoot << '\n'
              << "archiveRoot=" << config.archiveRoot << '\n'
              << "tempRoot=" << config.tempRoot << '\n'
              << "defaultUnknownCompatibility=" << config.defaultUnknownCompatibility << '\n'
              << "enableCompatibilityAudit=" << (config.enableCompatibilityAudit ? "true" : "false") << '\n'
              << "healthCheckEnabled=" << (config.healthCheckEnabled ? "true" : "false") << '\n'
              << "logLevel=" << config.logLevel << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    using huayan::foundation::config::parseServiceCli;
    const auto cli = parseServiceCli(argc, argv);

    try {
        const auto config = loadConfig();
        if (cli.printConfig) { printConfig(config); return 0; }

        auto repository = std::make_unique<huayan::infrastructure::governance::VersionRepository>(
            std::filesystem::path(config.recordRoot),
            std::filesystem::path(config.constraintRoot),
            std::filesystem::path(config.ruleRoot),
            std::filesystem::path(config.matrixRoot),
            std::filesystem::path(config.auditRoot),
            std::filesystem::path(config.archiveRoot));

        huayan::service::governanceversion::VersionServiceImpl service(std::move(repository));

        if (cli.healthCheck) { std::cout << config.serviceName << " health=ready\n"; return 0; }

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);

        std::cout << config.serviceName << " status=ready\n";
        while (g_running) std::this_thread::sleep_for(std::chrono::milliseconds(200));
        std::cout << config.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-governance-version failed: " << ex.what() << '\n';
        return 1;
    }
}
