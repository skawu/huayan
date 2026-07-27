// hy-service-adapter-mqtt 服务入口
// 职责：配置加载（环境变量）、Repository/Service 装配、生命周期编排（信号退出）。
// 样板参照 services/hy-service-runtime-engine/src/main.cpp。
#include "MqttRepository.h"
#include "MqttServiceImpl.h"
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

std::string envOrDefault(const char* name, const std::string& fallback) {
    const char* value = std::getenv(name);
    return (value && *value) ? value : fallback;
}

struct ServiceConfig {
    std::string serviceName{"hy-service-adapter-mqtt"};
    std::string brokerHost;          // 为空表示不自动接入 broker
    int         brokerPort{1883};
    std::string logLevel{"info"};
    int         reconnectIntervalSec{10};
};

ServiceConfig loadConfig() {
    ServiceConfig c;
    c.brokerHost = envOrDefault("HUAYAN_ADAPTER_MQTT_BROKER_HOST", c.brokerHost);
    try {
        c.brokerPort = std::stoi(envOrDefault("HUAYAN_ADAPTER_MQTT_BROKER_PORT",
                                              std::to_string(c.brokerPort)));
        c.reconnectIntervalSec = std::stoi(envOrDefault("HUAYAN_ADAPTER_MQTT_RECONNECT_SEC",
                                                        std::to_string(c.reconnectIntervalSec)));
    } catch (const std::exception&) { /* 非法数字保留默认值 */ }
    c.logLevel = envOrDefault("HUAYAN_ADAPTER_MQTT_LOG_LEVEL", c.logLevel);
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
    bool hc = false, pc = false;
    for (int i = 1; i < argc; ++i) {
        std::string a{argv[i]};
        if (a == "--health-check") hc = true;
        else if (a == "--print-config") pc = true;
    }
    try {
        auto cfg = loadConfig();
        if (pc) { printConfig(cfg); return 0; }
        if (hc) { std::cout << cfg.serviceName << " health=ready\n"; return 0; }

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
