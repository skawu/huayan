#include <huayan/domain/diagnostics/DiagnosticsModels.h>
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
    std::string serviceName{"hy-service-diagnostics-health"};
    std::string healthRoot{"/userdata/huayan/diagnostics/health"};
    std::string connRoot{"/userdata/huayan/diagnostics/connections"};
    std::string qualityRoot{"/userdata/huayan/diagnostics/quality"};
    std::string eventRoot{"/userdata/huayan/diagnostics/events"};
    std::string tempRoot{"/userdata/huayan/temp/diagnostics-health"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.healthRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_ROOT", c.healthRoot);
    c.connRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_CONN_ROOT", c.connRoot);
    c.qualityRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_QUALITY_ROOT", c.qualityRoot);
    c.eventRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_EVENT_ROOT", c.eventRoot);
    c.tempRoot = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_DIAGNOSTICS_HEALTH_LOG_LEVEL", c.logLevel); return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "healthRoot=" << c.healthRoot << '\n'
              << "connRoot=" << c.connRoot << '\n'
              << "qualityRoot=" << c.qualityRoot << '\n'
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
    } catch (const std::exception& ex) { std::cerr << "hy-service-diagnostics-health failed: " << ex.what() << '\n'; return 1; }
}
