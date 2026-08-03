#pragma once
/// Huayan MQTT Adapter 配置（Issue #1187）。
///
/// 纯标准 C++：不得引入 Qt / QML / paho 头文件。

#include <string>
#include <vector>

namespace Huayan::Adapters::Mqtt {

struct HyMqttAdapterConfig {
    /// Broker 连接串，例如 "tcp://localhost:1883"。
    std::string brokerUri = "tcp://localhost:1883";

    /// MQTT Client Id。
    std::string clientId = "huayan-runtime-adapter";

    /// 诊断用来源名称，投影到运行端诊断面板。
    std::string sourceName = "mqtt-broker";

    /// 保活间隔（秒）。
    int keepAliveSeconds = 20;

    /// 是否清理会话。
    bool cleanSession = true;

    /// 初次连接成功后是否自动重连。重连由 Adapter 持有，Qt 层不得拥有。
    bool automaticReconnect = true;

    /// 初次连接等待上限（毫秒）。超时视为明确失败，不得静默成功。
    int connectTimeoutMs = 3000;

    /// 订阅/发布 QoS。
    int qos = 1;

    /// 启动后自动订阅的主题过滤器。
    std::vector<std::string> subscriptions{
        "huayan/v1/tags/#",
        "_sys/discovery/#",
        "_sys/health/#",
    };
};

} // namespace Huayan::Adapters::Mqtt
