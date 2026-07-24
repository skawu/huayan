#pragma once
#include <huayan/domain/adapter/AdapterModels.h>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::adapter {

class ModbusRepository {
public:
    ModbusRepository() = default;

    domain::adapter::ModbusDevice addDevice(const domain::adapter::ModbusDevice& dev);
    std::optional<domain::adapter::ModbusDevice> getDevice(std::string_view deviceId) const;
    domain::adapter::ModbusRegister addRegister(const domain::adapter::ModbusRegister& reg);
    std::vector<domain::adapter::ModbusRegister> getRegisters(std::string_view deviceId) const;
    void writeValue(const domain::adapter::ModbusValue& v);
    std::optional<domain::adapter::ModbusValue> readValue(std::string_view registerId) const;
    std::vector<domain::adapter::ModbusValue> readAll(std::string_view deviceId) const;
    domain::adapter::AdapterStatus getStatus(std::string_view deviceId) const;
    void setConnected(std::string_view deviceId, bool connected);

    static std::string makeId(std::string_view prefix);
    static int64_t nowSec();

private:
    mutable std::mutex m_mutex;
    std::map<std::string, domain::adapter::ModbusDevice> m_devices;
    std::map<std::string, domain::adapter::ModbusRegister> m_registers;
    std::map<std::string, domain::adapter::ModbusValue> m_values;
    std::map<std::string, domain::adapter::AdapterStatus> m_status;
};

}  // namespace huayan::infrastructure::adapter
