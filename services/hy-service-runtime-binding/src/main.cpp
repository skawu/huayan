#include <huayan/domain/runtime/RuntimeModels.h>
#include "BindingRepository.h"
#include "BindingServiceImpl.h"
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
    const char* v = std::getenv(name);
    return (v && *v) ? v : fallback;
}
struct ServiceConfig {
    std::string serviceName{"hy-service-runtime-binding"};
    std::string bindingRoot{"/userdata/huayan/runtime/binding"};
    std::string evaluationRoot{"/userdata/huayan/runtime/binding/evaluations"};
    std::string tempRoot{"/userdata/huayan/temp/runtime-binding"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.bindingRoot = envOrDefault("HUAYAN_RUNTIME_BINDING_ROOT", c.bindingRoot);
    c.evaluationRoot = envOrDefault("HUAYAN_RUNTIME_BINDING_EVALUATION_ROOT", c.evaluationRoot);
    c.tempRoot = envOrDefault("HUAYAN_RUNTIME_BINDING_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_RUNTIME_BINDING_LOG_LEVEL", c.logLevel);
    return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "bindingRoot=" << c.bindingRoot << '\n'
              << "evaluationRoot=" << c.evaluationRoot << '\n'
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

        auto repo = std::make_shared<huayan::infrastructure::runtime::BindingRepository>(cfg.bindingRoot);
        auto svc  = std::make_shared<huayan::infrastructure::runtime::BindingServiceImpl>(repo);

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
        std::cout << cfg.serviceName << " status=ready\n";
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        std::cout << cfg.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-runtime-binding failed: " << ex.what() << '\n';
        return 1;
    }
}
