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
    std::string serviceName{"hy-service-diagnostics-health"};
    std::string healthRoot{"/userdata/huayan/diagnostics/health"};
    std::string subjectRoot{"/userdata/huayan/diagnostics/health/subjects"};
    std::string statusRoot{"/userdata/huayan/diagnostics/health/statuses"};
    std::string dependencyRoot{"/userdata/huayan/diagnostics/health/dependencies"};
    std::string snapshotRoot{"/userdata/huayan/diagnostics/health/snapshots"};
    std::string eventRoot{"/userdata/huayan/diagnostics/health/events"};
    std::string tempRoot{"/userdata/huayan/temp/diagnostics-health"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.healthRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_ROOT", c.healthRoot);
    c.subjectRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_SUBJECT_ROOT", c.subjectRoot);
    c.statusRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_STATUS_ROOT", c.statusRoot);
    c.dependencyRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_DEPENDENCY_ROOT", c.dependencyRoot);
    c.snapshotRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_SNAPSHOT_ROOT", c.snapshotRoot);
    c.eventRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_EVENT_ROOT", c.eventRoot);
    c.tempRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_LOG_LEVEL", c.logLevel);
    return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "healthRoot=" << c.healthRoot << '\n'
              << "subjectRoot=" << c.subjectRoot << '\n'
              << "statusRoot=" << c.statusRoot << '\n'
              << "dependencyRoot=" << c.dependencyRoot << '\n'
              << "snapshotRoot=" << c.snapshotRoot << '\n'
              << "eventRoot=" << c.eventRoot << '\n'
              << "tempRoot=" << c.tempRoot << '\n'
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
