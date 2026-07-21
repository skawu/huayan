#include "modbusclient.h"

extern "C" {
#include <modbus.h>
#include <errno.h>
}

#include <cstring>
#include <utility>

// ── 错误分类 ───────────────────────────────────────────────────

ModbusErrorType classifyModbusError(int modbusErrno)
{
    if (modbusErrno == 0)
        return ModbusErrorType::NoError;

    switch (modbusErrno) {
    case ETIMEDOUT:
        return ModbusErrorType::NoResponse;
    case EMBBADCRC:
        return ModbusErrorType::CrcError;
    case EMBMDATA:
        return ModbusErrorType::AddressError;
    case EINVAL:
    case EMBBADSLAVE:
    case EMBXILFUN:
    case EMBXILADD:
    case EMBXILVAL:
    case EMBXSFAIL:
    case EMBXACK:
    case EMBXSBUSY:
    case EMBXNACK:
    case EMBXMEMPAR:
    case EMBXGPATH:
    case EMBXGTAR:
    case EMBBADDATA:
    case EMBBADEXC:
    case EMBUNKEXC:
        return ModbusErrorType::ProtocolException;
    case ECONNRESET:
    case EPIPE:
    case ECONNABORTED:
    case ENOTCONN:
        return ModbusErrorType::ConnectionError;
    default:
        return ModbusErrorType::ConnectionError; // 未知错误归类为连接错误
    }
}

// ───────────────────────────────────────────────────────────────

ModbusClient::ModbusClient() = default;

ModbusClient::~ModbusClient()
{
    disconnect();
}

ModbusClient::ModbusClient(ModbusClient &&other) noexcept
    : m_ctx(std::exchange(other.m_ctx, nullptr))
    , m_state(std::exchange(other.m_state, ModbusConnectionState::Disconnected))
    , m_lastErrorType(std::exchange(other.m_lastErrorType, ModbusErrorType::NoError))
    , m_lastErrno(std::exchange(other.m_lastErrno, 0))
    , m_host(std::move(other.m_host))
    , m_port(std::exchange(other.m_port, 502))
    , m_ownsFd(std::exchange(other.m_ownsFd, true))
{
}

ModbusClient &ModbusClient::operator=(ModbusClient &&other) noexcept
{
    if (this != &other) {
        freeContext();
        m_ctx = std::exchange(other.m_ctx, nullptr);
        m_state = std::exchange(other.m_state, ModbusConnectionState::Disconnected);
        m_lastErrorType = std::exchange(other.m_lastErrorType, ModbusErrorType::NoError);
        m_lastErrno = std::exchange(other.m_lastErrno, 0);
        m_host = std::move(other.m_host);
        m_port = std::exchange(other.m_port, 502);
        m_ownsFd = std::exchange(other.m_ownsFd, true);
    }
    return *this;
}

// ── 内部方法 ───────────────────────────────────────────────────

void ModbusClient::freeContext()
{
    if (m_ctx) {
        if (m_ownsFd && m_state == ModbusConnectionState::Connected)
            ::modbus_close(m_ctx);
        ::modbus_free(m_ctx);
        m_ctx = nullptr;
    }
    m_state = ModbusConnectionState::Disconnected;
}

void ModbusClient::updateError(int modbusErrno)
{
    m_lastErrno = modbusErrno;
    m_lastErrorType = classifyModbusError(modbusErrno);
}

// ── 连接管理 ───────────────────────────────────────────────────

bool ModbusClient::connect(const std::string &host, int port)
{
    if (m_ctx) {
        freeContext();
    }

    m_host = host;
    m_port = port;
    m_state = ModbusConnectionState::Connecting;

    m_ctx = ::modbus_new_tcp(host.c_str(), port);
    if (!m_ctx) {
        m_state = ModbusConnectionState::Error;
        m_lastErrorType = ModbusErrorType::ConnectionError;
        m_lastErrno = ENOMEM;
        return false;
    }

    ::modbus_set_slave(m_ctx, 1);

    if (::modbus_connect(m_ctx) == -1) {
        const int savedErrno = errno;
        updateError(savedErrno);
        m_state = ModbusConnectionState::Error;
        ::modbus_free(m_ctx);
        m_ctx = nullptr;
        return false;
    }

    m_state = ModbusConnectionState::Connected;
    m_lastErrorType = ModbusErrorType::NoError;
    m_lastErrno = 0;
    m_ownsFd = true;
    return true;
}

void ModbusClient::disconnect()
{
    freeContext();
}

bool ModbusClient::isConnected() const
{
    return m_state == ModbusConnectionState::Connected && m_ctx != nullptr;
}

ModbusConnectionState ModbusClient::state() const
{
    return m_state;
}

// ── 配置 ───────────────────────────────────────────────────────

void ModbusClient::setSlave(int slaveId)
{
    if (m_ctx)
        ::modbus_set_slave(m_ctx, slaveId);
}

void ModbusClient::setResponseTimeout(int sec, int usec)
{
    if (m_ctx)
        ::modbus_set_response_timeout(m_ctx, sec, usec);
}

void ModbusClient::setByteTimeout(int sec, int usec)
{
    if (m_ctx)
        ::modbus_set_byte_timeout(m_ctx, sec, usec);
}

void ModbusClient::setErrorRecovery()
{
    if (m_ctx) {
        ::modbus_set_error_recovery(m_ctx,
            static_cast<modbus_error_recovery_mode>(
                MODBUS_ERROR_RECOVERY_LINK | MODBUS_ERROR_RECOVERY_PROTOCOL));
    }
}

// ── 寄存器读取 ─────────────────────────────────────────────────

bool ModbusClient::readHoldingRegisters(int addr, int nb, std::vector<uint16_t> &dest)
{
    if (!isConnected()) return false;

    dest.clear();
    dest.resize(static_cast<size_t>(nb), 0);

    int rc = ::modbus_read_registers(m_ctx, addr, nb, dest.data());
    if (rc == -1) {
        updateError(errno);
        // 连接级错误 → 标记断开
        if (m_lastErrorType == ModbusErrorType::ConnectionError) {
            m_state = ModbusConnectionState::Error;
        }
        return false;
    }
    m_lastErrorType = ModbusErrorType::NoError;
    m_lastErrno = 0;
    return true;
}

bool ModbusClient::readInputRegisters(int addr, int nb, std::vector<uint16_t> &dest)
{
    if (!isConnected()) return false;

    dest.clear();
    dest.resize(static_cast<size_t>(nb), 0);

    int rc = ::modbus_read_input_registers(m_ctx, addr, nb, dest.data());
    if (rc == -1) {
        updateError(errno);
        if (m_lastErrorType == ModbusErrorType::ConnectionError) {
            m_state = ModbusConnectionState::Error;
        }
        return false;
    }
    m_lastErrorType = ModbusErrorType::NoError;
    m_lastErrno = 0;
    return true;
}

bool ModbusClient::readCoils(int addr, int nb, std::vector<uint8_t> &dest)
{
    if (!isConnected()) return false;

    dest.clear();
    dest.resize(static_cast<size_t>(nb), 0);

    int rc = ::modbus_read_bits(m_ctx, addr, nb, dest.data());
    if (rc == -1) {
        updateError(errno);
        if (m_lastErrorType == ModbusErrorType::ConnectionError) {
            m_state = ModbusConnectionState::Error;
        }
        return false;
    }
    m_lastErrorType = ModbusErrorType::NoError;
    m_lastErrno = 0;
    return true;
}

// ── 寄存器写入 ─────────────────────────────────────────────────

bool ModbusClient::writeRegister(int addr, uint16_t value)
{
    if (!isConnected()) return false;

    int rc = ::modbus_write_register(m_ctx, addr, value);
    if (rc == -1) {
        updateError(errno);
        if (m_lastErrorType == ModbusErrorType::ConnectionError) {
            m_state = ModbusConnectionState::Error;
        }
        return false;
    }
    m_lastErrorType = ModbusErrorType::NoError;
    m_lastErrno = 0;
    return true;
}

bool ModbusClient::writeCoil(int addr, bool value)
{
    if (!isConnected()) return false;

    int rc = ::modbus_write_bit(m_ctx, addr, value ? 1 : 0);
    if (rc == -1) {
        updateError(errno);
        if (m_lastErrorType == ModbusErrorType::ConnectionError) {
            m_state = ModbusConnectionState::Error;
        }
        return false;
    }
    m_lastErrorType = ModbusErrorType::NoError;
    m_lastErrno = 0;
    return true;
}

// ── 错误处理 ───────────────────────────────────────────────────

ModbusErrorType ModbusClient::lastErrorType() const
{
    return m_lastErrorType;
}

std::string ModbusClient::lastErrorString() const
{
    if (m_lastErrno == 0) return {};
    const char *s = ::modbus_strerror(m_lastErrno);
    return s ? std::string(s) : std::string();
}

int ModbusClient::lastErrno() const
{
    return m_lastErrno;
}

// ── 测试支持 ───────────────────────────────────────────────────

bool ModbusClient::setSocketFd(int fd)
{
    if (fd < 0) return false;

    freeContext();

    // 创建一个 TCP 上下文，然后替换其套接字
    m_ctx = ::modbus_new_tcp("127.0.0.1", 0);
    if (!m_ctx) {
        m_state = ModbusConnectionState::Error;
        return false;
    }

    ::modbus_set_socket(m_ctx, fd);
    m_state = ModbusConnectionState::Connected;
    m_ownsFd = false; // 不拥有 fd，由调用者管理
    m_host = "test";
    m_port = 0;
    m_lastErrorType = ModbusErrorType::NoError;
    m_lastErrno = 0;
    return true;
}

_modbus *ModbusClient::nativeHandle() const
{
    return m_ctx;
}
