#include <huayan/domain/security/SecurityModels.h>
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
    std::string serviceName{"hy-service-security-permission"};
    std::string policyRoot{"/userdata/huayan/security/permission/policies"};
    std::string grantRoot{"/userdata/huayan/security/permission/grants"};
    std::string scopeRoot{"/userdata/huayan/security/permission/scopes"};
    std::string tempRoot{"/userdata/huayan/temp/security-permission"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.policyRoot = envOrDefault("HUAYAN_SECURITY_PERMISSION_POLICY_ROOT", c.policyRoot);
    c.grantRoot = envOrDefault("HUAYAN_SECURITY_PERMISSION_GRANT_ROOT", c.grantRoot);
    c.scopeRoot = envOrDefault("HUAYAN_SECURITY_PERMISSION_SCOPE_ROOT", c.scopeRoot);
    c.tempRoot = envOrDefault("HUAYAN_SECURITY_PERMISSION_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_SECURITY_PERMISSION_LOG_LEVEL", c.logLevel); return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "policyRoot=" << c.policyRoot << '\n'
              << "grantRoot=" << c.grantRoot << '\n'
              << "scopeRoot=" << c.scopeRoot << '\n'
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
    } catch (const std::exception& ex) { std::cerr << "hy-service-security-permission failed: " << ex.what() << '\n'; return 1; }
}
