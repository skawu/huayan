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
    std::string serviceName{"hy-service-security-identity"};
    std::string userRoot{"/userdata/huayan/security/identity/users"};
    std::string roleRoot{"/userdata/huayan/security/identity/roles"};
    std::string orgRoot{"/userdata/huayan/security/identity/orgs"};
    std::string sessionRoot{"/userdata/huayan/security/identity/sessions"};
    std::string tempRoot{"/userdata/huayan/temp/security-identity"};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.userRoot = envOrDefault("HUAYAN_SECURITY_IDENTITY_USER_ROOT", c.userRoot);
    c.roleRoot = envOrDefault("HUAYAN_SECURITY_IDENTITY_ROLE_ROOT", c.roleRoot);
    c.orgRoot = envOrDefault("HUAYAN_SECURITY_IDENTITY_ORG_ROOT", c.orgRoot);
    c.sessionRoot = envOrDefault("HUAYAN_SECURITY_IDENTITY_SESSION_ROOT", c.sessionRoot);
    c.tempRoot = envOrDefault("HUAYAN_SECURITY_IDENTITY_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_SECURITY_IDENTITY_LOG_LEVEL", c.logLevel); return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "userRoot=" << c.userRoot << '\n'
              << "roleRoot=" << c.roleRoot << '\n'
              << "orgRoot=" << c.orgRoot << '\n'
              << "sessionRoot=" << c.sessionRoot << '\n'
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
    } catch (const std::exception& ex) { std::cerr << "hy-service-security-identity failed: " << ex.what() << '\n'; return 1; }
}
