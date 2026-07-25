#include "ModbusRepository.h"
#include <chrono>
#include <random>
#include <sstream>

namespace huayan::infrastructure::adapter {

int64_t ModbusRepository::nowSec() {
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}
std::string ModbusRepository::makeId(std::string_view p) {
    static thread_local std::mt19937 rng(std::random_device{}());
    std::ostringstream os; os<<p<<"_"<<std::hex<<rng(); return os.str();
}

auto ModbusRepository::addDevice(const domain::adapter::ModbusDevice& dev) -> domain::adapter::ModbusDevice {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto d=dev; d.deviceId=d.deviceId.empty()?makeId("dev"):d.deviceId;
    m_devices[d.deviceId]=d; m_status[d.deviceId].adapterId=d.deviceId;
    return d;
}
auto ModbusRepository::getDevice(std::string_view id) const -> std::optional<domain::adapter::ModbusDevice> {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it=m_devices.find(std::string(id)); return it!=m_devices.end()?std::optional{it->second}:std::nullopt;
}
auto ModbusRepository::addRegister(const domain::adapter::ModbusRegister& reg) -> domain::adapter::ModbusRegister {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto r=reg; r.registerId=r.registerId.empty()?makeId("reg"):r.registerId;
    m_registers[r.registerId]=r; return r;
}
std::vector<domain::adapter::ModbusRegister> ModbusRepository::getRegisters(std::string_view deviceId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::adapter::ModbusRegister> result;
    for(auto&[_,r]:m_registers) if(r.deviceId==deviceId) result.push_back(r);
    return result;
}
void ModbusRepository::writeValue(const domain::adapter::ModbusValue& v){
    std::lock_guard<std::mutex> lock(m_mutex);
    auto val=v; val.timestamp=nowSec(); val.valid=true; m_values[v.registerId]=val;
}
auto ModbusRepository::readValue(std::string_view regId) const -> std::optional<domain::adapter::ModbusValue> {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it=m_values.find(std::string(regId)); return it!=m_values.end()?std::optional{it->second}:std::nullopt;
}
std::vector<domain::adapter::ModbusValue> ModbusRepository::readAll(std::string_view deviceId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::adapter::ModbusValue> r;
    for(auto&[rid,reg]:m_registers) if(reg.deviceId==deviceId){
        auto it=m_values.find(rid); if(it!=m_values.end()) r.push_back(it->second);
    }
    return r;
}
auto ModbusRepository::getStatus(std::string_view deviceId) const -> domain::adapter::AdapterStatus {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it=m_status.find(std::string(deviceId));
    return it!=m_status.end()?it->second:domain::adapter::AdapterStatus{std::string(deviceId)};
}
void ModbusRepository::setConnected(std::string_view deviceId, bool connected) {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto& s=m_status[std::string(deviceId)]; s.state=connected?domain::adapter::ConnectionState::connected:domain::adapter::ConnectionState::error;
    if(connected) s.lastConnected=nowSec(); else ++s.errorCount;
}

}  // namespace huayan::infrastructure::adapter
