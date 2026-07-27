#include <huayan/domain/runtime/RuntimeModels.h>
#include "RuntimeRepository.h"
#include "RuntimeServiceImpl.h"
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
std::string envOrDefault(const char* name, const std::string& fallback) {
    const char* value = std::getenv(name);
    return (value && *value) ? value : fallback;
}
struct ServiceConfig {
    std::string serviceName{"hy-service-runtime-engine"};
    std::string runtimeRoot{"/userdata/huayan/runtime/engine"};
    std::string instanceRoot{"/userdata/huayan/runtime/engine/instances"};
    std::string contextRoot{"/userdata/huayan/runtime/engine/contexts"};
    std::string tempRoot{"/userdata/huayan/temp/runtime-engine"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.runtimeRoot = envOrDefault("HUAYAN_RUNTIME_ENGINE_ROOT", c.runtimeRoot);
    c.instanceRoot = envOrDefault("HUAYAN_RUNTIME_ENGINE_INSTANCE_ROOT", c.instanceRoot);
    c.contextRoot = envOrDefault("HUAYAN_RUNTIME_ENGINE_CONTEXT_ROOT", c.contextRoot);
    c.tempRoot = envOrDefault("HUAYAN_RUNTIME_ENGINE_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_RUNTIME_ENGINE_LOG_LEVEL", c.logLevel);
    return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "runtimeRoot=" << c.runtimeRoot << '\n'
              << "instanceRoot=" << c.instanceRoot << '\n'
              << "contextRoot=" << c.contextRoot << '\n'
              << "tempRoot=" << c.tempRoot << '\n'
              << "healthCheckEnabled=" << (c.healthCheckEnabled ? "true" : "false") << '\n'
              << "logLevel=" << c.logLevel << '\n';
}
}  // namespace

int main(int argc, char** argv) {
    bool hc = false, pc = false;
    for (int i = 1; i < argc; ++i) {
        std::string a{argv[i]};
        if (a == "--health-check") hc = true;
        else if (a == "--print-config") pc = true;
    }
    try {
        auto cfg = loadConfig();
        if (pc) {
            printConfig(cfg);
            return 0;
        }
        if (hc) {
            std::cout << cfg.serviceName << " health=ready\n";
            return 0;
        }

        auto repo = std::make_shared<huayan::infrastructure::runtime::RuntimeRepository>(
            cfg.instanceRoot, cfg.contextRoot);
        auto svc  = std::make_shared<huayan::infrastructure::runtime::RuntimeServiceImpl>(repo);

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
        std::cout << cfg.serviceName << " status=ready\n";
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        std::cout << cfg.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-runtime-engine failed: " << ex.what() << '\n';
        return 1;
    }
}
