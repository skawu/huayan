#pragma once

#include "HyValue.h"

#include <string>

namespace huayan::protocols {

/// @brief 协议适配器监听器（替代 Qt 信号，保持 Qt-free / headless）
///
/// 实现方将收到的连接状态与点位值回调给宿主，不引入 QObject / 信号槽。
class IProtocolAdapterListener {
public:
    virtual ~IProtocolAdapterListener() = default;

    virtual void onConnected() = 0;
    virtual void onDisconnected() = 0;
    virtual void onConnectionError(const std::string &error) = 0;
    virtual void onTagValueReceived(const std::string &tagName,
                                    const Huayan::Core::HyValue &value) = 0;
    virtual void onTagValueWritten(const std::string &tagName, bool success) = 0;
};

/// @brief MQTT 适配器配置（ADR-006 最小安全起步：仅 MQTT）
struct MqttAdapterConfig {
    std::string brokerUrl;          ///< Broker 地址，如 "tcp://192.168.1.100:1883"
    std::string clientId;           ///< 客户端 ID
    std::string username;           ///< 用户名（可选）
    std::string password;           ///< 密码（可选）
    int keepAliveInterval = 60;     ///< 保活间隔（秒）
    bool cleanSession = true;       ///< 清洁会话
    int reconnectIntervalMs = 5000; ///< 重连间隔（毫秒）
    int timeoutMs = 5000;           ///< 超时时间（毫秒）
};

/// @brief 协议适配器统一配置（当前仅承载 MQTT）
using ProtocolAdapterConfig = MqttAdapterConfig;

/// @brief 协议适配器 canonical 契约（Qt-free，headless）
///
/// ADR-006 指定 src/protocols 为受控基础设施适配层家。值类型复用
/// Huayan::Core::HyValue（避免第二套值规范源）。真实传输由实现子类
/// （如 PahoMqttAdapter wrapper over hy_gateway 的 HyMqttAdapter）承载。
class IProtocolAdapter {
public:
    virtual ~IProtocolAdapter() = default;

    /// @brief 建立连接
    virtual bool connect() = 0;

    /// @brief 断开连接
    virtual void disconnect() = 0;

    /// @brief 检查连接状态
    virtual bool isConnected() const = 0;

    /// @brief 读取点位值（结果经监听器回调）
    virtual bool readTag(const std::string &tagName) = 0;

    /// @brief 写入点位值
    virtual bool writeTag(const std::string &tagName,
                          const Huayan::Core::HyValue &value) = 0;

    /// @brief 配置适配器
    virtual void configure(const ProtocolAdapterConfig &config) = 0;

    /// @brief 设置监听器（替代信号）
    virtual void setListener(IProtocolAdapterListener *listener) = 0;

    /// @brief 获取适配器类型标识（如 "mqtt"）
    virtual std::string adapterType() const = 0;
};

} // namespace huayan::protocols
