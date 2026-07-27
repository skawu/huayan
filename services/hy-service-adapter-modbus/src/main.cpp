// hy-service-adapter-modbus 服务入口
// 职责：配置加载（环境变量）、Repository/Service 装配、生命周期编排（信号退出）。
// 样板参照 services/hy-service-runtime-engine/src/main.cpp。
#include "ModbusRepository.h"
#include "ModbusServiceImpl.h"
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
    std::string serviceName{"hy-service-adapter-modbus"};
    std::string deviceHost;          // 为空表示不自动接入设备
    int         slaveId{1};
    bool        tcp{true};
    std::string logLevel{"info"};
    int         reconnectIntervalSec{10};
};

ServiceConfig loadConfig() {
    ServiceConfig c;
    c.deviceHost = envOrDefault("HUAYAN_ADAPTER_MODBUS_DEVICE_HOST", c.deviceHost);
    try {
        c.slaveId = std::stoi(envOrDefault("HUAYAN_ADAPTER_MODBUS_SLAVE_ID",
                                           std::to_string(c.slaveId)));
        c.reconnectIntervalSec = std::stoi(envOrDefault("HUAYAN_ADAPTER_MODBUS_RECONNECT_SEC",
                                                        std::to_string(c.reconnectIntervalSec)));
    } catch (const std::exception&) { /* 非法数字保留默认值 */ }
    c.tcp = envOrDefault("HUAYAN_ADAPTER_MODBUS_MODE", "tcp") != "rtu";
    c.logLevel = envOrDefault("HUAYAN_ADAPTER_MODBUS_LOG_LEVEL", c.logLevel);
    return c;
}

void printConfig(const ServiceConfig& c) {
    std::cout << "serviceName=" << c.serviceName << '\n'
              << "deviceHost=" << (c.deviceHost.empty() ? "(unset)" : c.deviceHost) << '\n'
              << "slaveId=" << c.slaveId << '\n'
              << "mode=" << (c.tcp ? "tcp" : "rtu") << '\n'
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

        auto repo = std::make_shared<huayan::infrastructure::adapter::ModbusRepository>();
        auto svc  = std::make_shared<huayan::infrastructure::adapter::ModbusServiceImpl>(repo);

        // 配置了设备时自动注册并接入；失败不退出，主循环内按间隔重连
        std::string deviceId;
        if (!cfg.deviceHost.empty()) {
            auto dev = svc->addDevice(cfg.deviceHost, cfg.slaveId, cfg.tcp);
            deviceId = dev.deviceId;
            svc->connect(deviceId);
            auto st = svc->status(deviceId);
            std::cout << cfg.serviceName << " device=" << cfg.deviceHost
                      << " slave=" << cfg.slaveId
                      << " state=" << (st.state == huayan::domain::adapter::ConnectionState::connected
                                           ? "connected" : "error") << '\n';
        }

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);
        std::cout << cfg.serviceName << " status=ready\n";

        auto lastReconnect = std::chrono::steady_clock::now();
        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            if (deviceId.empty()) continue;
            auto now = std::chrono::steady_clock::now();
            if (now - lastReconnect < std::chrono::seconds(cfg.reconnectIntervalSec)) continue;
            lastReconnect = now;
            if (svc->status(deviceId).state != huayan::domain::adapter::ConnectionState::connected) {
                svc->connect(deviceId);
            }
        }

        std::cout << cfg.serviceName << " status=stopped\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "hy-service-adapter-modbus failed: " << ex.what() << '\n';
        return 1;
    }
}
