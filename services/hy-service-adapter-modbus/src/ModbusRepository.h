#pragma once
#include <huayan/domain/adapter/AdapterModels.h>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// 前向声明 libmodbus 类型
struct _modbus;
using modbus_t = struct _modbus;

namespace huayan::infrastructure::adapter {

class ModbusRepository {
public:
    ModbusRepository();
    ~ModbusRepository();

    // ── 设备管理（跨 session 持久） ──
    domain::adapter::ModbusDevice addDevice(const domain::adapter::ModbusDevice& dev);
    std::optional<domain::adapter::ModbusDevice> getDevice(std::string_view deviceId) const;

    // ── 寄存器定义 ──
    domain::adapter::ModbusRegister addRegister(const domain::adapter::ModbusRegister& reg);
    std::vector<domain::adapter::ModbusRegister> getRegisters(std::string_view deviceId) const;

    // ── 真实 Modbus 读写（通过 libmodbus TCP） ──
    void writeValue(const domain::adapter::ModbusValue& v);
    std::optional<domain::adapter::ModbusValue> readValue(std::string_view registerId);
    std::vector<domain::adapter::ModbusValue> readAll(std::string_view deviceId);

    // ── 连接生命周期 ──
    domain::adapter::AdapterStatus connect(std::string_view deviceId);
    void disconnect(std::string_view deviceId);
    domain::adapter::AdapterStatus getStatus(std::string_view deviceId) const;

    static std::string makeId(std::string_view prefix);
    static int64_t nowSec();

private:
    modbus_t* openConnection(const domain::adapter::ModbusDevice& dev, std::string& outError);
    void closeConnection(std::string_view deviceId);
    int resolveFunctionCode(int fc) const;

    mutable std::recursive_mutex m_mutex;
    std::map<std::string, domain::adapter::ModbusDevice> m_devices;
    std::map<std::string, domain::adapter::ModbusRegister> m_registers;
    mutable std::map<std::string, domain::adapter::ModbusValue> m_values;
    std::map<std::string, domain::adapter::AdapterStatus> m_status;

    // 活跃的 libmodbus 连接（device_id → modbus_t*）
    struct ConnCtx {
        modbus_t* ctx = nullptr;
        std::string host;
        int port = 502;
    };
    std::map<std::string, std::unique_ptr<ConnCtx>> m_connections;
};

}  // namespace huayan::infrastructure::adapter
