#ifndef HUAYAN_CORE_SERVICES_IMPL_MODBUSCLIENT_H
#define HUAYAN_CORE_SERVICES_IMPL_MODBUSCLIENT_H

#include "../iprotocoladapter.h"

#include <cstdint>
#include <string>
#include <vector>

struct _modbus;

/// @brief Modbus 客户端连接状态枚举
enum class ModbusConnectionState {
    Disconnected,  ///< 未连接
    Connecting,    ///< 正在连接
    Connected,     ///< 已连接
    Reconnecting,  ///< 重连中
    Error          ///< 连接错误
};

/// @brief Modbus 错误分类
enum class ModbusErrorType {
    NoError,           ///< 无错误
    NoResponse,        ///< 无响应（超时）
    CrcError,          ///< CRC 校验错误
    AddressError,      ///< 地址越界
    ProtocolException, ///< 协议异常（功能码不支持等）
    ConnectionError    ///< 连接错误（连接断开、管道断）
};

/// @brief 将 libmodbus errno 值分类为 ModbusErrorType
ModbusErrorType classifyModbusError(int modbusErrno);

/// @brief ModbusClient — libmodbus 的轻量级 C++ 封装
///
/// 提供对 modbus 上下文的完整生命周期管理，不依赖 Qt/QObject。
/// 支持 TCP 连接/断连、超时配置、寄存器读写、错误分类与连接状态跟踪。
///
/// 设计原则：
///   - 无 Qt 依赖，纯 C++20
///   - 可独立测试（通过 setSocketFd 注入测试套接字）
///   - 线程不安全（调用者需保证线程安全）
///
class ModbusClient
{
public:
    ModbusClient();
    ~ModbusClient();

    // 禁止拷贝
    ModbusClient(const ModbusClient &) = delete;
    ModbusClient &operator=(const ModbusClient &) = delete;

    // 允许移动
    ModbusClient(ModbusClient &&other) noexcept;
    ModbusClient &operator=(ModbusClient &&other) noexcept;

    // ── 连接管理 ─────────────────────────────────────────

    /// @brief 创建 TCP 上下文并建立连接
    /// @param host 主机地址
    /// @param port TCP 端口（默认 502）
    /// @return true 连接成功
    bool connect(const std::string &host, int port);

    /// @brief 断开连接并释放上下文
    void disconnect();

    /// @brief 检查连接状态
    bool isConnected() const;

    /// @brief 获取连接状态枚举
    ModbusConnectionState state() const;

    // ── 配置 ─────────────────────────────────────────────

    /// @brief 设置 Modbus 从站 ID
    void setSlave(int slaveId);

    /// @brief 设置响应超时（秒/微秒）
    void setResponseTimeout(int sec, int usec);

    /// @brief 设置字节间超时（秒/微秒）
    void setByteTimeout(int sec, int usec);

    /// @brief 设置错误恢复模式（链接+协议恢复）
    void setErrorRecovery();

    // ── 寄存器读取 ───────────────────────────────────────

    /// @brief 读取保持寄存器
    /// @param addr 起始地址（0-based）
    /// @param nb 寄存器数量
    /// @param[out] dest 读取结果
    /// @return true 成功（结果在 dest 中）
    bool readHoldingRegisters(int addr, int nb, std::vector<uint16_t> &dest);

    /// @brief 读取输入寄存器
    bool readInputRegisters(int addr, int nb, std::vector<uint16_t> &dest);

    /// @brief 读取线圈
    bool readCoils(int addr, int nb, std::vector<uint8_t> &dest);

    // ── 寄存器写入 ───────────────────────────────────────

    /// @brief 写入单个保持寄存器
    bool writeRegister(int addr, uint16_t value);

    /// @brief 写入单个线圈
    bool writeCoil(int addr, bool value);

    // ── 错误处理 ─────────────────────────────────────────

    /// @brief 获取最近一次错误类型
    ModbusErrorType lastErrorType() const;

    /// @brief 获取最近一次 libmodbus 错误字符串
    std::string lastErrorString() const;

    /// @brief 获取最近一次 errno 值
    int lastErrno() const;

    // ── 测试支持 ─────────────────────────────────────────

    /// @brief 使用已有套接字文件描述符初始化（测试用，绕过 connect）
    /// @param fd TCP 套接字文件描述符
    /// @warning 调用后 context 由 ModbusClient 接管，调用者不应再关闭 fd
    bool setSocketFd(int fd);

    /// @brief 获取底层 modbus_t 指针（高级用途，谨慎使用）
    _modbus *nativeHandle() const;

private:
    void freeContext();
    void updateError(int modbusErrno);
    bool isSocketConnected() const;

    _modbus *m_ctx = nullptr;
    ModbusConnectionState m_state = ModbusConnectionState::Disconnected;
    ModbusErrorType m_lastErrorType = ModbusErrorType::NoError;
    int m_lastErrno = 0;
    std::string m_host;
    int m_port = 502;
    bool m_ownsFd = true;
};

#endif // HUAYAN_CORE_SERVICES_IMPL_MODBUSCLIENT_H
