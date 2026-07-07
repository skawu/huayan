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
    std::string serviceName{"hy-service-storage-history"};
    std::string historyRoot{"/userdata/huayan/storage/history"};
    std::string pointRoot{"/userdata/huayan/storage/history/points"};
    std::string sampleRoot{"/userdata/huayan/storage/history/samples"};
    std::string eventRoot{"/userdata/huayan/storage/history/events"};
    std::string policyRoot{"/userdata/huayan/storage/history/policies"};
    std::string tempRoot{"/userdata/huayan/temp/storage-history"};
    int defaultRetentionDays{30};
    int maxQueryLimit{10000};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.historyRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_ROOT", c.historyRoot);
    c.pointRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_POINT_ROOT", c.pointRoot);
    c.sampleRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_SAMPLE_ROOT", c.sampleRoot);
    c.eventRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_EVENT_ROOT", c.eventRoot);
    c.policyRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_POLICY_ROOT", c.policyRoot);
    c.tempRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_STORAGE_HISTORY_LOG_LEVEL", c.logLevel);
    return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "historyRoot=" << c.historyRoot << '\n'
              << "pointRoot=" << c.pointRoot << '\n'
              << "sampleRoot=" << c.sampleRoot << '\n'
              << "eventRoot=" << c.eventRoot << '\n'
              << "policyRoot=" << c.policyRoot << '\n'
              << "tempRoot=" << c.tempRoot << '\n'
              << "defaultRetentionDays=" << c.defaultRetentionDays << '\n'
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
