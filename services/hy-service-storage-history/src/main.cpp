#include <huayan/domain/storage/HistoryModels.h>
#include "HistoryRepository.h"
#include "HistoryServiceImpl.h"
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
    std::string serviceName{"hy-service-storage-history"};
    std::string storageRoot{"/userdata/huayan/storage/history"};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.storageRoot = envOrDefault("HUAYAN_STORAGE_HISTORY_ROOT", c.storageRoot);
    c.logLevel    = envOrDefault("HUAYAN_STORAGE_HISTORY_LOG_LEVEL", c.logLevel);
    return c;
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
            std::cout << "serviceName="  << cfg.serviceName << '\n'
                      << "storageRoot="  << cfg.storageRoot << '\n'
                      << "logLevel="     << cfg.logLevel    << '\n';
            return 0;
        }
        if (hc) {
            std::cout << cfg.serviceName << " health=ready\n";
            return 0;
        }

        auto repo = std::make_shared<huayan::infrastructure::storage::HistoryRepository>(cfg.storageRoot);
        auto svc  = std::make_shared<huayan::infrastructure::storage::HistoryServiceImpl>(repo);

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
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
