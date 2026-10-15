#include <huayan/domain/runtime/RuntimeModels.h>
#include "RuntimeRepository.h"
#include "RuntimeServiceImpl.h"
#include "RuntimePackageOperatorCli.h"
#include <huayan/foundation/config/ServiceConfig.h>
#include "schema_wiring.h"
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <thread>

namespace {
std::atomic_bool g_running{true};
void handleSignal(int) { g_running = false; }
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
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig c;
    c.runtimeRoot = provider.get("runtime.engine.runtimeRoot",
        "HUAYAN_RUNTIME_ENGINE_ROOT", c.runtimeRoot);
    c.instanceRoot = provider.get("runtime.engine.instanceRoot",
        "HUAYAN_RUNTIME_ENGINE_INSTANCE_ROOT", c.instanceRoot);
    c.contextRoot = provider.get("runtime.engine.contextRoot",
        "HUAYAN_RUNTIME_ENGINE_CONTEXT_ROOT", c.contextRoot);
    c.tempRoot = provider.get("runtime.engine.tempRoot",
        "HUAYAN_RUNTIME_ENGINE_TEMP_ROOT", c.tempRoot);
    c.logLevel = provider.get("runtime.engine.logLevel",
        "HUAYAN_RUNTIME_ENGINE_LOG_LEVEL", c.logLevel);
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
    // One-shot package/environment actions do not launch the long-lived service
    // and never pretend that activation alone starts industrial execution.
    if (argc > 1 && std::string_view(argv[1]) == "runtime-package")
        return huayan::service::runtimeengine::runRuntimePackageOperator(argc, argv);
    using huayan::foundation::config::parseServiceCli;
    const auto cli = parseServiceCli(argc, argv);
    try {
        auto cfg = loadConfig();
        if (cli.printConfig) {
            printConfig(cfg);
            return 0;
        }
        if (cli.healthCheck) {
            std::cout << cfg.serviceName << " health=ready\n";
            return 0;
        }

        auto repo = std::make_shared<huayan::infrastructure::runtime::RuntimeRepository>(
            cfg.instanceRoot, cfg.contextRoot);
        auto svc  = std::make_shared<huayan::infrastructure::runtime::RuntimeServiceImpl>(repo);

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
    huayan::service::runtimeengine::runSchemaWiringSelfCheck();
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
