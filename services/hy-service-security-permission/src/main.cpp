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
    const char* value = std::getenv(name);
    return (value && *value) ? value : fallback;
}
struct ServiceConfig {
    std::string serviceName{"hy-service-security-permission"};
    std::string permissionRoot{"/userdata/huayan/security/permission"};
    std::string roleRoot{"/userdata/huayan/security/permission/roles"};
    std::string grantRoot{"/userdata/huayan/security/permission/grants"};
    std::string policyRefRoot{"/userdata/huayan/security/permission/policy-refs"};
    std::string tempRoot{"/userdata/huayan/temp/security-permission"};
    bool defaultDeny{true};
    bool healthCheckEnabled{true};
    std::string logLevel{"info"};
};
ServiceConfig loadConfig() {
    ServiceConfig c;
    c.permissionRoot = envOrDefault("HUAYAN_SECURITY_PERMISSION_ROOT", c.permissionRoot);
    c.roleRoot = envOrDefault("HUAYAN_SECURITY_PERMISSION_ROLE_ROOT", c.roleRoot);
    c.grantRoot = envOrDefault("HUAYAN_SECURITY_PERMISSION_GRANT_ROOT", c.grantRoot);
    c.policyRefRoot = envOrDefault("HUAYAN_SECURITY_PERMISSION_POLICY_REF_ROOT", c.policyRefRoot);
    c.tempRoot = envOrDefault("HUAYAN_SECURITY_PERMISSION_TEMP_ROOT", c.tempRoot);
    c.logLevel = envOrDefault("HUAYAN_SECURITY_PERMISSION_LOG_LEVEL", c.logLevel);
    return c;
}
void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "permissionRoot=" << c.permissionRoot << '\n'
              << "roleRoot=" << c.roleRoot << '\n'
              << "grantRoot=" << c.grantRoot << '\n'
              << "policyRefRoot=" << c.policyRefRoot << '\n'
              << "tempRoot=" << c.tempRoot << '\n'
              << "defaultDeny=" << (c.defaultDeny ? "true" : "false") << '\n'
              << "healthCheckEnabled=" << (c.healthCheckEnabled ? "true" : "false") << '\n'
              << "logLevel=" << c.logLevel << '\n';
}
}  // namespace

int main(int argc, char** argv) {
    bool healthCheck = false;
    bool printConfigOnly = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg{argv[i]};
        if (arg == "--health-check") healthCheck = true;
        else if (arg == "--print-config") printConfigOnly = true;
    }
    try {
        const auto config = loadConfig();
        if (printConfigOnly) { printConfig(config); return 0; }
        if (healthCheck) { std::cout << config.serviceName << " health=ready\n"; return 0; }
        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
        std::cout << config.serviceName << " status=ready\n";
        while (g_running) std::this_thread::sleep_for(std::chrono::milliseconds(200));
        std::cout << config.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-security-permission failed: " << ex.what() << '\n';
        return 1;
    }
}
