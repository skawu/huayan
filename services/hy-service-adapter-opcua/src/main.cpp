// hy-service-adapter-opcua 服务入口
// 职责：配置加载（环境变量 + 可选 JSON 文件）、Repository/Service 装配、生命周期编排（信号退出）。
// 配置加载器：huayan::foundation::config::ServiceConfigProvider（基于 rapidjson）。
#include "OpcuaRepository.h"
#include "OpcuaServiceImpl.h"
#include <huayan/foundation/config/ServiceConfig.h>
#include "schema_wiring.h"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace {
std::atomic_bool g_running{true};
void handleSignal(int) { g_running = false; }

struct ServiceConfig {
    std::string serviceName{"hy-service-adapter-opcua"};
    std::string endpointUrl;         // 为空表示不自动接入服务器，如 opc.tcp://host:4840
    std::string logLevel{"info"};
    int         reconnectIntervalSec{10};
};

ServiceConfig loadConfig() {
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig c;
    c.endpointUrl = provider.get("adapter.opcua.endpointUrl",
        "HUAYAN_ADAPTER_OPCUA_ENDPOINT_URL", c.endpointUrl);
    c.reconnectIntervalSec = static_cast<int>(provider.getInt(
        "adapter.opcua.reconnectIntervalSec",
        "HUAYAN_ADAPTER_OPCUA_RECONNECT_SEC", c.reconnectIntervalSec));
    c.logLevel = provider.get("adapter.opcua.logLevel",
        "HUAYAN_ADAPTER_OPCUA_LOG_LEVEL", c.logLevel);
    return c;
}

void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "endpointUrl=" << (c.endpointUrl.empty() ? "(unset)" : c.endpointUrl) << '\n'
              << "reconnectIntervalSec=" << c.reconnectIntervalSec << '\n'
              << "logLevel=" << c.logLevel << '\n';
}
}  // namespace

int main(int argc, char** argv) {
    using huayan::foundation::config::parseServiceCli;
    const auto cli = parseServiceCli(argc, argv);
    try {
        auto cfg = loadConfig();
        if (cli.printConfig) { printConfig(cfg); return 0; }
        if (cli.healthCheck) { std::cout << cfg.serviceName << " health=ready\n"; return 0; }

        auto repo = std::make_shared<huayan::infrastructure::adapter::OpcuaRepository>();
        auto svc  = std::make_shared<huayan::infrastructure::adapter::OpcuaServiceImpl>(repo);

        // 配置了 endpoint 时自动注册并接入；失败不退出，主循环内按间隔重连
        std::string endpointId;
        if (!cfg.endpointUrl.empty()) {
            auto ep = svc->addEndpoint(cfg.endpointUrl);
            endpointId = ep.endpointId;
            svc->connect(endpointId);
            auto st = svc->status(endpointId);
            std::cout << cfg.serviceName << " endpoint=" << cfg.endpointUrl
                      << " state=" << (st.state == huayan::domain::adapter::ConnectionState::connected
                                           ? "connected" : "error") << '\n';
        }

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
    huayan::service::adapteropcua::runSchemaWiringSelfCheck();
        std::cout << cfg.serviceName << " status=ready\n";

        auto lastReconnect = std::chrono::steady_clock::now();
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            if (endpointId.empty()) continue;
            auto now = std::chrono::steady_clock::now();
            if (now - lastReconnect < std::chrono::seconds(cfg.reconnectIntervalSec)) continue;
            lastReconnect = now;
            if (svc->status(endpointId).state != huayan::domain::adapter::ConnectionState::connected) {
                svc->connect(endpointId);
            }
        }

        if (!endpointId.empty()) svc->disconnect(endpointId);
        std::cout << cfg.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-adapter-opcua failed: " << ex.what() << '\n';
        return 1;
    }
}
