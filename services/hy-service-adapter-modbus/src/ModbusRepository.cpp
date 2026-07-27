#include "ModbusRepository.h"
#include <modbus.h>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <random>
#include <sstream>

namespace huayan::infrastructure::adapter {

int64_t ModbusRepository::nowSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string ModbusRepository::makeId(std::string_view prefix)
{
    static thread_local std::mt19937 rng(std::random_device{}());
    std::ostringstream os;
    os << prefix << "_" << std::hex << rng();
    return os.str();
}

int ModbusRepository::resolveFunctionCode(int fc) const
{
    // 仅支持标准 Modbus 功能码
    if (fc >= 1 && fc <= 4) return fc;
    return 3;  // 默认 holding register
}

ModbusRepository::ModbusRepository() = default;

ModbusRepository::~ModbusRepository()
{
    for (auto& [id, ctx] : m_connections) {
        if (ctx && ctx->ctx) {
            modbus_close(ctx->ctx);
            modbus_free(ctx->ctx);
        }
    }
}

// ───────────────────────────────────────────────────────────
//  连接管理
// ───────────────────────────────────────────────────────────

modbus_t* ModbusRepository::openConnection(const domain::adapter::ModbusDevice& dev,
                                            std::string& outError)
{
    if (!dev.tcp || dev.host.empty()) {
        outError = "only modbus TCP is supported; host is required";
        return nullptr;
    }

    // 解析 host:port
    std::string host = dev.host;
    int port = 502;
    auto colon = host.find_last_of(':');
    if (colon != std::string::npos) {
        port = std::stoi(host.substr(colon + 1));
        host = host.substr(0, colon);
    }

    modbus_t* ctx = modbus_new_tcp(host.c_str(), port);
    if (!ctx) {
        outError = "modbus_new_tcp failed for " + dev.host;
        return nullptr;
    }

    // 设置超时
    modbus_set_response_timeout(ctx, 3, 0);

    // 设置从站 ID
    modbus_set_slave(ctx, dev.slaveId);

    // 连接
    if (modbus_connect(ctx) != 0) {
        outError = std::string("modbus_connect failed: ") + modbus_strerror(errno);
        modbus_free(ctx);
        return nullptr;
    }

    return ctx;
}

void ModbusRepository::closeConnection(std::string_view deviceId)
{
    auto it = m_connections.find(std::string(deviceId));
    if (it != m_connections.end() && it->second && it->second->ctx) {
        modbus_close(it->second->ctx);
        modbus_free(it->second->ctx);
    }
    m_connections.erase(std::string(deviceId));
}

domain::adapter::AdapterStatus ModbusRepository::connect(std::string_view deviceId)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    closeConnection(deviceId);

    auto dev = getDevice(deviceId);
    if (!dev) {
        domain::adapter::AdapterStatus st{std::string(deviceId)};
        st.state = domain::adapter::ConnectionState::error;
        st.detail = "device not found";
        m_status[std::string(deviceId)] = st;
        return st;
    }

    auto& s = m_status[std::string(deviceId)];
    s.adapterId = std::string(deviceId);
    s.state = domain::adapter::ConnectionState::connecting;

    std::string err;
    modbus_t* ctx = openConnection(*dev, err);
    if (!ctx) {
        s.state = domain::adapter::ConnectionState::error;
        s.detail = err;
        ++s.errorCount;
        return s;
    }

    auto conn = std::make_unique<ConnCtx>();
    conn->ctx = ctx;
    conn->host = dev->host;
    conn->port = (dev->host.find_last_of(':') != std::string::npos)
                     ? std::stoi(dev->host.substr(dev->host.find_last_of(':') + 1))
                     : 502;
    m_connections[std::string(deviceId)] = std::move(conn);

    s.state = domain::adapter::ConnectionState::connected;
    s.lastConnected = nowSec();
    s.detail.clear();
    return s;
}

void ModbusRepository::disconnect(std::string_view deviceId)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    closeConnection(deviceId);
    auto& s = m_status[std::string(deviceId)];
    s.state = domain::adapter::ConnectionState::disconnected;
}

domain::adapter::AdapterStatus ModbusRepository::getStatus(std::string_view deviceId) const
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_status.find(std::string(deviceId));
    if (it != m_status.end()) return it->second;
    domain::adapter::AdapterStatus st{std::string(deviceId)};
    return st;
}

// ───────────────────────────────────────────────────────────
//  设备管理
// ───────────────────────────────────────────────────────────

auto ModbusRepository::addDevice(const domain::adapter::ModbusDevice& dev)
    -> domain::adapter::ModbusDevice
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto d = dev;
    d.deviceId = d.deviceId.empty() ? makeId("dev") : d.deviceId;
    m_devices[d.deviceId] = d;
    m_status[d.deviceId].adapterId = d.deviceId;
    return d;
}

auto ModbusRepository::getDevice(std::string_view id) const
    -> std::optional<domain::adapter::ModbusDevice>
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto it = m_devices.find(std::string(id));
    return it != m_devices.end() ? std::optional{it->second} : std::nullopt;
}

// ───────────────────────────────────────────────────────────
//  寄存器定义
// ───────────────────────────────────────────────────────────

auto ModbusRepository::addRegister(const domain::adapter::ModbusRegister& reg)
    -> domain::adapter::ModbusRegister
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto r = reg;
    r.registerId = r.registerId.empty() ? makeId("reg") : r.registerId;
    m_registers[r.registerId] = r;
    return r;
}

std::vector<domain::adapter::ModbusRegister> ModbusRepository::getRegisters(
    std::string_view deviceId) const
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    std::vector<domain::adapter::ModbusRegister> result;
    for (const auto& [_, r] : m_registers) {
        if (r.deviceId == deviceId) result.push_back(r);
    }
    return result;
}

// ───────────────────────────────────────────────────────────
//  真实 Modbus 读写
// ───────────────────────────────────────────────────────────

void ModbusRepository::writeValue(const domain::adapter::ModbusValue& v)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    auto val = v;
    val.timestamp = nowSec();
    val.valid = false;

    // 查找寄存器定义获取地址和功能码
    auto rit = m_registers.find(v.registerId);
    if (rit == m_registers.end()) {
        m_values[v.registerId] = val;
        return;
    }

    const auto& reg = rit->second;
    auto cit = m_connections.find(reg.deviceId);

    // 尝试通过真实连接写入
    if (cit != m_connections.end() && cit->second && cit->second->ctx) {
        int slaveId = 1;
        auto dit = m_devices.find(reg.deviceId);
        if (dit != m_devices.end()) slaveId = dit->second.slaveId;

        int fc = resolveFunctionCode(reg.functionCode);
        modbus_set_slave(cit->second->ctx, slaveId);

        if (fc == 3 || fc == 4) {
            // 写 holding register（单寄存器）
            uint16_t raw = static_cast<uint16_t>(val.value * reg.scale);
            if (modbus_write_register(cit->second->ctx, reg.address, raw) == 1) {
                val.valid = true;
            }
        } else if (fc == 1) {
            // 写线圈
            int coilVal = (val.value != 0.0) ? 1 : 0;
            if (modbus_write_bit(cit->second->ctx, reg.address, coilVal) == 1) {
                val.valid = true;
            }
        }
    }

    // 本地缓存（即使写入失败也缓存最后尝试的值）
    m_values[v.registerId] = val;
}

std::optional<domain::adapter::ModbusValue> ModbusRepository::readValue(
    std::string_view registerId)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);

    auto rit = m_registers.find(std::string(registerId));
    if (rit == m_registers.end()) {
        // 无寄存器定义，返回缓存值
        auto vit = m_values.find(std::string(registerId));
        return vit != m_values.end() ? std::optional{vit->second} : std::nullopt;
    }

    const auto& reg = rit->second;
    auto cit = m_connections.find(reg.deviceId);

    // 尝试真实读取
    if (cit != m_connections.end() && cit->second && cit->second->ctx) {
        domain::adapter::ModbusValue val{reg.registerId};
        val.timestamp = nowSec();

        // 计算从站 ID
        int slaveId = 1;
        auto dit = m_devices.find(reg.deviceId);
        if (dit != m_devices.end()) {
            slaveId = dit->second.slaveId;
        }

        modbus_set_slave(cit->second->ctx, slaveId);

        int fc = resolveFunctionCode(reg.functionCode);
        if (fc == 3 || fc == 4) {
            uint16_t dest[1] = {0};
            if (modbus_read_registers(cit->second->ctx, reg.address, 1, dest) == 1) {
                val.value = static_cast<double>(dest[0]) / reg.scale + reg.offset;
                val.valid = true;
            }
        } else if (fc == 2) {
            uint8_t dest[1] = {0};
            if (modbus_read_input_bits(cit->second->ctx, reg.address, 1, dest) == 1) {
                val.value = dest[0] ? 1.0 : 0.0;
                val.valid = true;
            }
        } else if (fc == 1) {
            uint8_t dest[1] = {0};
            if (modbus_read_bits(cit->second->ctx, reg.address, 1, dest) == 1) {
                val.value = dest[0] ? 1.0 : 0.0;
                val.valid = true;
            }
        }

        m_values[reg.registerId] = val;
        return val;
    }

    // 无连接时回退到本地缓存
    auto vit = m_values.find(std::string(registerId));
    if (vit != m_values.end()) return vit->second;
    return std::nullopt;
}

std::vector<domain::adapter::ModbusValue> ModbusRepository::readAll(
    std::string_view deviceId)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    std::vector<domain::adapter::ModbusValue> result;
    for (const auto& [rid, reg] : m_registers) {
        if (reg.deviceId == deviceId) {
            auto val = readValue(rid);
            if (val) result.push_back(*val);
        }
    }
    return result;
}

}  // namespace huayan::infrastructure::adapter
