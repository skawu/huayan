#include <huayan/domain/runtime/RuntimeModels.h>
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
    std::string serviceName{"hy-service-runtime-alarm"};
    std::string alarmRoot{"/userdata/huayan/runtime/alarm"};
    std::string stateRoot{"/userdata/huayan/runtime/alarm/states"};
    std::string eventRoot{"/userdata/huayan/runtime/alarm/events"};
    std::string tempRoot{"/userdata/huayan/temp/runtime-alarm"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.alarmRoot = envOrDefault("HUAYAN_RUNTIME_ALARM_ROOT", c.alarmRoot);
    c.stateRoot = envOrDefault("HUAYAN_RUNTIME_ALARM_STATE_ROOT", c.stateRoot);
    c.eventRoot = envOrDefault("HUAYAN_RUNTIME_ALARM_EVENT_ROOT", c.eventRoot);
    c.tempRoot = envOrDefault("HUAYAN_RUNTIME_ALARM_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_RUNTIME_ALARM_LOG_LEVEL", c.logLevel); return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "alarmRoot=" << c.alarmRoot << '\n'
              << "stateRoot=" << c.stateRoot << '\n'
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
    } catch (const std::exception& ex) { std::cerr << "hy-service-runtime-alarm failed: " << ex.what() << '\n'; return 1; }
}
