// hy-service-adapter-mqtt 服务入口
// 职责：配置加载（环境变量 + 可选 JSON 文件）、Repository/Service 装配、生命周期编排（信号退出）。
// 配置加载器：huayan::foundation::config::ServiceConfigProvider（基于 rapidjson）。
#include "MqttRepository.h"
#include "MqttServiceImpl.h"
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
    std::string serviceName{"hy-service-adapter-mqtt"};
    std::string brokerHost;          // 为空表示不自动接入 broker
    int         brokerPort{1883};
    std::string logLevel{"info"};
    int         reconnectIntervalSec{10};
};

ServiceConfig loadConfig() {
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig c;
    c.brokerHost = provider.get("adapter.mqtt.brokerHost",
        "HUAYAN_ADAPTER_MQTT_BROKER_HOST", c.brokerHost);
    c.brokerPort = static_cast<int>(provider.getInt("adapter.mqtt.brokerPort",
        "HUAYAN_ADAPTER_MQTT_BROKER_PORT", c.brokerPort));
    c.reconnectIntervalSec = static_cast<int>(provider.getInt(
        "adapter.mqtt.reconnectIntervalSec",
        "HUAYAN_ADAPTER_MQTT_RECONNECT_SEC", c.reconnectIntervalSec));
    c.logLevel = provider.get("adapter.mqtt.logLevel",
        "HUAYAN_ADAPTER_MQTT_LOG_LEVEL", c.logLevel);
    return c;
}

void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "brokerHost=" << (c.brokerHost.empty() ? "(unset)" : c.brokerHost) << '\n'
              << "brokerPort=" << c.brokerPort << '\n'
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

        auto repo = std::make_shared<huayan::infrastructure::adapter::MqttRepository>();
        auto svc  = std::make_shared<huayan::infrastructure::adapter::MqttServiceImpl>(repo);

        // 配置了 broker 时自动注册并接入；失败不退出，主循环内按间隔重连
        std::string brokerId;
        if (!cfg.brokerHost.empty()) {
            auto broker = svc->addBroker(cfg.brokerHost, cfg.brokerPort);
            brokerId = broker.brokerId;
            svc->connect(brokerId);
            auto st = svc->status(brokerId);
            std::cout << cfg.serviceName << " broker=" << cfg.brokerHost << ':' << cfg.brokerPort
                      << " state=" << (st.state == huayan::domain::adapter::ConnectionState::connected
                                           ? "connected" : "error") << '\n';
        }

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
    huayan::service::adaptermqtt::runSchemaWiringSelfCheck();
        std::cout << cfg.serviceName << " status=ready\n";

        auto lastReconnect = std::chrono::steady_clock::now();
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            if (brokerId.empty()) continue;
            auto now = std::chrono::steady_clock::now();
            if (now - lastReconnect < std::chrono::seconds(cfg.reconnectIntervalSec)) continue;
            lastReconnect = now;
            if (svc->status(brokerId).state != huayan::domain::adapter::ConnectionState::connected) {
                svc->connect(brokerId);
            }
        }

        if (!brokerId.empty()) svc->disconnect(brokerId);
        std::cout << cfg.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-adapter-mqtt failed: " << ex.what() << '\n';
        return 1;
    }
}
