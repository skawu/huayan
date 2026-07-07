#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

namespace {
std::atomic_bool g_running{true};
void handleSignal(int) { g_running = false; }
std::string envOrDefault(const char* name, const std::string& fallback) {
    const char* value = std::getenv(name);
    return (value && *value) ? value : fallback;
}
struct ServiceConfig {
    std::string serviceName{"hy-service-governance-audit"};
    std::string auditRoot{"/userdata/huayan/governance/audit"};
    std::string eventRoot{"/userdata/huayan/governance/audit/events"};
    std::string archiveRoot{"/userdata/huayan/governance/audit/archives"};
    std::string tempRoot{"/userdata/huayan/temp/governance-audit"};
    int maxQueryLimit{1000};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.auditRoot = envOrDefault("HUAYAN_GOVERNANCE_AUDIT_ROOT", c.auditRoot);
    c.eventRoot = envOrDefault("HUAYAN_GOVERNANCE_AUDIT_EVENT_ROOT", c.eventRoot);
    c.archiveRoot = envOrDefault("HUAYAN_GOVERNANCE_AUDIT_ARCHIVE_ROOT", c.archiveRoot);
    c.tempRoot = envOrDefault("HUAYAN_GOVERNANCE_AUDIT_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_GOVERNANCE_AUDIT_LOG_LEVEL", c.logLevel);
    return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "auditRoot=" << c.auditRoot << '\n'
              << "eventRoot=" << c.eventRoot << '\n'
              << "archiveRoot=" << c.archiveRoot << '\n'
              << "tempRoot=" << c.tempRoot << '\n'
              << "maxQueryLimit=" << c.maxQueryLimit << '\n'
              << "healthCheckEnabled=" << (c.healthCheckEnabled ? "true" : "false") << '\n'
              << "logLevel=" << c.logLevel << '\n';
}
}  // namespace

int main(int argc, char** argv) {
    bool healthCheck = false;
    bool printConfigOnly = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg{argv[i]};
        if (arg == "--health-check") healthCheck = true;
        else if (arg == "--print-config") printConfigOnly = true;
    }
    const auto config = loadConfig();
    if (printConfigOnly) { printConfig(config); return 0; }
    if (healthCheck) { std::cout << config.serviceName << " health=ready\n"; return 0; }
    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);
    std::cout << config.serviceName << " status=ready\n";
    while (g_running) std::this_thread::sleep_for(std::chrono::milliseconds(200));
    std::cout << config.serviceName << " status=stopped\n";
    return 0;
}
