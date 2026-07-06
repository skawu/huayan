#include "RuntimeService.h"
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>

namespace {

std::atomic_bool g_running{true};
void handleSignal(int) { g_running = false; }

struct ServiceConfig {
    std::string serviceName{"hy-service-runtime-binding"};
    std::string srvRoot{"/userdata/huayan/runtime/binding"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};

void printConfig(const ServiceConfig& config) {
    std::cout << "serviceName=" << config.serviceName << '\n'
              << "srvRoot=" << config.srvRoot << '\n'
              << "healthCheckEnabled=" << (config.healthCheckEnabled ? "true" : "false") << '\n'
              << "logLevel=" << config.logLevel << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    bool healthCheck = false, printConfigOnly = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg{argv[i]};
        if (arg == "--health-check") healthCheck = true;
        else if (arg == "--print-config") printConfigOnly = true;
    }
    try {
        const ServiceConfig config;
        if (printConfigOnly) { printConfig(config); return 0; }
        if (healthCheck) { std::cout << config.serviceName << " health=ready\n"; return 0; }
        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
        std::cout << config.serviceName << " status=ready\n";
        while (g_running) std::this_thread::sleep_for(std::chrono::milliseconds(200));
        std::cout << config.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-runtime-binding failed: " << ex.what() << '\n';
        return 1;
    }
}
