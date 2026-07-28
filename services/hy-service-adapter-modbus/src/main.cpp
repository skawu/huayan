// hy-service-adapter-modbus 服务入口
// 职责：配置加载（环境变量 + 可选 JSON 文件）、Repository/Service 装配、生命周期编排（信号退出）。
// 配置加载器：huayan::foundation::config::ServiceConfigProvider（基于 rapidjson）。
#include "ModbusRepository.h"
#include "ModbusServiceImpl.h"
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
    std::string serviceName{"hy-service-adapter-modbus"};
    std::string deviceHost;          // 为空表示不自动接入设备
    int         slaveId{1};
    bool        tcp{true};
    std::string logLevel{"info"};
    int         reconnectIntervalSec{10};
};

ServiceConfig loadConfig() {
    using huayan::foundation::config::ServiceConfigProvider;
    ServiceConfigProvider provider;
    ServiceConfig c;
    c.deviceHost = provider.get("adapter.modbus.deviceHost",
        "HUAYAN_ADAPTER_MODBUS_DEVICE_HOST", c.deviceHost);
    c.slaveId = static_cast<int>(provider.getInt("adapter.modbus.slaveId",
        "HUAYAN_ADAPTER_MODBUS_SLAVE_ID", c.slaveId));
    c.reconnectIntervalSec = static_cast<int>(provider.getInt(
        "adapter.modbus.reconnectIntervalSec",
        "HUAYAN_ADAPTER_MODBUS_RECONNECT_SEC", c.reconnectIntervalSec));
    c.tcp = provider.get("adapter.modbus.mode",
        "HUAYAN_ADAPTER_MODBUS_MODE", "tcp") != "rtu";
    c.logLevel = provider.get("adapter.modbus.logLevel",
        "HUAYAN_ADAPTER_MODBUS_LOG_LEVEL", c.logLevel);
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
    using huayan::foundation::config::parseServiceCli;
    const auto cli = parseServiceCli(argc, argv);
    try {
        auto cfg = loadConfig();
        if (cli.printConfig) { printConfig(cfg); return 0; }
        if (cli.healthCheck) { std::cout << cfg.serviceName << " health=ready\n"; return 0; }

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
    huayan::service::adaptermodbus::runSchemaWiringSelfCheck();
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
