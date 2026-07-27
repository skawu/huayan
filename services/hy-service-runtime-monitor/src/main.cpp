#include <huayan/domain/runtime/RuntimeModels.h>
#include "MonitorRepository.h"
#include "MonitorServiceImpl.h"
#include <huayan/foundation/config/ServiceConfig.h>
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
struct ServiceConfig {
    std::string serviceName{"hy-service-runtime-monitor"};
    std::string storageRoot{"/userdata/huayan/runtime/monitor"};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig c;
    c.storageRoot = provider.get("runtime.monitor.storageRoot",
        "HUAYAN_RUNTIME_MONITOR_ROOT", c.storageRoot);
    c.logLevel    = provider.get("runtime.monitor.logLevel",
        "HUAYAN_RUNTIME_MONITOR_LOG_LEVEL", c.logLevel);
    return c;
}
}  // namespace

int main(int argc, char** argv) {
    using huayan::foundation::config::parseServiceCli;
    const auto cli = parseServiceCli(argc, argv);
    try {
        auto cfg = loadConfig();
        if (cli.printConfig) {
            std::cout << "serviceName="  << cfg.serviceName << '\n'
                      << "storageRoot="  << cfg.storageRoot << '\n'
                      << "logLevel="     << cfg.logLevel    << '\n';
            return 0;
        }
        if (cli.healthCheck) {
            std::cout << cfg.serviceName << " health=ready\n";
            return 0;
        }

        auto repo = std::make_shared<huayan::infrastructure::runtime::MonitorRepository>(cfg.storageRoot);
        auto svc  = std::make_shared<huayan::infrastructure::runtime::MonitorServiceImpl>(repo);

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
        std::cout << cfg.serviceName << " status=ready\n";
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        std::cout << cfg.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-runtime-monitor failed: " << ex.what() << '\n';
        return 1;
    }
}
