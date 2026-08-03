#pragma once
/// Huayan 运行时写侧端口（Issue #1187）。
///
/// Qt 投影层需要下发控制命令时，只允许通过本端口，而不得持有协议客户端、
/// 不得自行 publish/subscribe MQTT Topic。Adapter 层实现该端口。
///
/// 纯标准 C++：不得引入 Qt 或协议库头文件。

#include <string>

namespace Huayan::Messaging {

class IHyRuntimeCommandPort {
public:
    virtual ~IHyRuntimeCommandPort() = default;

    /// 会话是否就绪（已连接且可下发）。无 Broker 时必须返回 false。
    virtual bool isReady() const = 0;

    /// 写入一个 Tag 值。失败时返回 false 并通过 @p error 给出明确原因，
    /// 不得静默成功。
    virtual bool writeTag(const std::string& tagPath, double value, std::string* error) = 0;

    /// 请求订阅（观测）一个 Tag。失败时返回 false 并给出原因。
    virtual bool observeTag(const std::string& tagPath, std::string* error) = 0;
};

} // namespace Huayan::Messaging
