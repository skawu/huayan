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
    std::string serviceName{"hy-service-runtime-state"};
    std::string stateRoot{"/userdata/huayan/runtime/state"};
    std::string valueRoot{"/userdata/huayan/runtime/state/values"};
    std::string snapshotRoot{"/userdata/huayan/runtime/state/snapshots"};
    std::string subscriptionRoot{"/userdata/huayan/runtime/state/subscriptions"};
    std::string tempRoot{"/userdata/huayan/temp/runtime-state"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.stateRoot = envOrDefault("HUAYAN_RUNTIME_STATE_ROOT", c.stateRoot);
    c.valueRoot = envOrDefault("HUAYAN_RUNTIME_STATE_VALUE_ROOT", c.valueRoot);
    c.snapshotRoot = envOrDefault("HUAYAN_RUNTIME_STATE_SNAPSHOT_ROOT", c.snapshotRoot);
    c.subscriptionRoot = envOrDefault("HUAYAN_RUNTIME_STATE_SUBSCRIPTION_ROOT", c.subscriptionRoot);
    c.tempRoot = envOrDefault("HUAYAN_RUNTIME_STATE_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_RUNTIME_STATE_LOG_LEVEL", c.logLevel); return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "stateRoot=" << c.stateRoot << '\n'
              << "valueRoot=" << c.valueRoot << '\n'
              << "snapshotRoot=" << c.snapshotRoot << '\n'
              << "subscriptionRoot=" << c.subscriptionRoot << '\n'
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
    } catch (const std::exception& ex) { std::cerr << "hy-service-runtime-state failed: " << ex.what() << '\n'; return 1; }
}
