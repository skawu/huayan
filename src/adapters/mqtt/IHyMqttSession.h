#pragma once
/// Huayan MQTT 会话抽象（Issue #1187）。
///
/// MQTT 会话生命周期（连接、断开、重连、订阅、发布、协议错误）完全属于
/// Adapter 边界。Runtime Qt 层不得持有本接口的协议实现，只能通过
/// Huayan::Messaging::IHyRuntimeCommandPort 下发命令。
///
/// 纯标准 C++：不得引入 Qt / QML / paho 头文件。

#include <string>

namespace Huayan::Adapters::Mqtt {

class IHyMqttSession {
public:
    virtual ~IHyMqttSession() = default;

    /// 建立会话。失败时返回 false 并通过 @p error 给出明确原因。
    virtual bool start(std::string* error) = 0;

    /// 关闭会话，释放协议资源。可重复调用。
    virtual void stop() = 0;

    /// 当前是否处于已连接状态。
    virtual bool isConnected() const = 0;

    /// 订阅主题过滤器。未连接时必须失败。
    virtual bool subscribe(const std::string& topicFilter, std::string* error) = 0;

    /// 发布报文。未连接时必须失败。
    virtual bool publish(const std::string& topic, const std::string& payload, std::string* error) = 0;
};

} // namespace Huayan::Adapters::Mqtt
