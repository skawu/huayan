#include <huayan/domain/storage/HistoryModels.h>
#include "HistoryRepository.h"
#include "HistoryServiceImpl.h"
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
#include <thread>

namespace {
std::atomic_bool g_running{true};
void handleSignal(int) { g_running = false; }
struct ServiceConfig {
    std::string serviceName{"hy-service-storage-history"};
    std::string storageRoot{"/userdata/huayan/storage/history"};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig c;
    c.storageRoot = provider.get("storage.history.storageRoot",
        "HUAYAN_STORAGE_HISTORY_ROOT", c.storageRoot);
    c.logLevel    = provider.get("storage.history.logLevel",
        "HUAYAN_STORAGE_HISTORY_LOG_LEVEL", c.logLevel);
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

        auto repo = std::make_shared<huayan::infrastructure::storage::HistoryRepository>(cfg.storageRoot);
        auto svc  = std::make_shared<huayan::infrastructure::storage::HistoryServiceImpl>(repo);

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
    huayan::service::storagehistory::runSchemaWiringSelfCheck();
        std::cout << cfg.serviceName << " status=ready\n";
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        std::cout << cfg.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-storage-history failed: " << ex.what() << '\n';
        return 1;
    }
}
