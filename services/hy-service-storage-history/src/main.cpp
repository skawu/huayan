#include <huayan/domain/storage/StorageModels.h>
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
    const char* v = std::getenv(name); return (v && *v) ? v : fallback;
}
struct ServiceConfig {
    std::string serviceName{"hy-service-storage-history"};
    std::string historyRoot{"/userdata/huayan/storage/history"};
    std::string trendRoot{"/userdata/huayan/storage/history/trends"};
    std::string eventRoot{"/userdata/huayan/storage/history/events"};
    std::string tempRoot{"/userdata/huayan/temp/storage-history"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.historyRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_ROOT", c.historyRoot);
    c.trendRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_TREND_ROOT", c.trendRoot);
    c.eventRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_EVENT_ROOT", c.eventRoot);
    c.tempRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_STORAGE_HISTORY_LOG_LEVEL", c.logLevel); return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "historyRoot=" << c.historyRoot << '\n'
              << "trendRoot=" << c.trendRoot << '\n'
              << "eventRoot=" << c.eventRoot << '\n'
              << "tempRoot=" << c.tempRoot << '\n'
              << "healthCheckEnabled=" << (c.healthCheckEnabled ? "true" : "false") << '\n'
              << "logLevel=" << c.logLevel << '\n';
}
}  // namespace

int main(int argc, char** argv) {
    bool hc = false, pc = false;
    for (int i = 1; i < argc; ++i) { std::string a{argv[i]}; if (a == "--health-check") hc = true; else if (a == "--print-config") pc = true; }
    try {
        auto cfg = loadConfig();
        if (pc) { printConfig(cfg); return 0; }
        if (hc) { std::cout << cfg.serviceName << " health=ready\n"; return 0; }
        std::signal(SIGINT, handleSignal); std::signal(SIGTERM, handleSignal);
        std::cout << cfg.serviceName << " status=ready\n";
        while (g_running) std::this_thread::sleep_for(std::chrono::milliseconds(200));
        std::cout << cfg.serviceName << " status=stopped\n"; return 0;
    } catch (const std::exception& ex) { std::cerr << "hy-service-storage-history failed: " << ex.what() << '\n'; return 1; }
}
