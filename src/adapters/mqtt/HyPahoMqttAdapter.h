#pragma once
/// Huayan MQTT Adapter（基于 paho.mqtt.c 的 **异步** C API，Issue #1187 / #1188）。
///
/// 依赖方向：
///   paho.mqtt.c (MQTTAsync) -> HyPahoMqttAdapter -> hy_messaging 受控消息/端口 -> Qt 投影 -> QML
///
/// 边界约束：
/// - MQTT 会话（连接、断开、重连、订阅、发布、协议错误、Broker 生命周期）
///   全部收敛在本类；
/// - 不得引入 Qt / QML；
/// - 不得引入 paho-mqtt-cpp；
/// - 本类使用 `MQTTAsync_*` API，因此必须链接 **异步** Paho 库
///   （shared: paho-mqtt3a / static: paho-mqtt3a-static），不得链接同步的
///   paho-mqtt3c；
/// - 本头文件不暴露任何 paho 类型，协议句柄以不透明指针持有，
///   使组合根可以在不接触协议头文件的前提下装配本 Adapter；
/// - 无 Broker 时 start() 返回明确失败，不静默成功。
///
/// 连接状态语义（Issue #1188）：
/// - 只有 **主会话** 事件（连接成功、连接丢失、连接失败、stop）可以改变连接状态；
/// - 报文解析错误、不支持的编码、订阅失败等协议诊断 **只写诊断来源**
///   （`<sourceName>/protocol`），绝不改变主会话连接状态；
/// - connected 回调幂等：只有 false→true 转换才触发自动订阅；
/// - stop() 之后的迟到回调不得把状态重新置为 connected。

#include "HyMqttAdapterConfig.h"
#include "IHyMqttSession.h"

#include "../../messaging/ports/HyRuntimeContracts.h"
#include "../../messaging/ports/IHyRuntimeCommandPort.h"

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <string>

namespace Huayan::Messaging {
class HyEmbeddedBus;
}

namespace Huayan::Adapters::Mqtt {

class HyPahoMqttAdapter final
    : public IHyMqttSession
    , public Huayan::Messaging::IHyRuntimeCommandPort {
public:
    HyPahoMqttAdapter(Huayan::Messaging::HyEmbeddedBus* bus, HyMqttAdapterConfig config);
    ~HyPahoMqttAdapter() override;

    HyPahoMqttAdapter(const HyPahoMqttAdapter&) = delete;
    HyPahoMqttAdapter& operator=(const HyPahoMqttAdapter&) = delete;

    const HyMqttAdapterConfig& config() const { return m_config; }

    /// 主会话来源标识：连接状态的唯一权威来源名。
    const std::string& primarySourceName() const { return m_config.sourceName; }

    /// 协议诊断来源标识：报文/编码错误只写这里，不影响连接状态。
    std::string protocolDiagnosticSource() const;

    // ── IHyMqttSession ────────────────────────────────────────
    bool start(std::string* error) override;
    void stop() override;
    bool isConnected() const override;
    bool subscribe(const std::string& topicFilter, std::string* error) override;
    bool publish(const std::string& topic, const std::string& payload, std::string* error) override;

    // ── IHyRuntimeCommandPort ─────────────────────────────────
    bool isReady() const override;
    bool writeTag(const std::string& tagPath, double value, std::string* error) override;
    bool observeTag(const std::string& tagPath, std::string* error) override;

    // ── 协议事件入口 ───────────────────────────────────────────
    // 由 paho 回调线程调用；单元测试亦可直接驱动，从而在没有 Broker 的
    // 情况下覆盖“消息到达 / 断线 / 协议错误”路径。

    /// 主会话连接成功。幂等：重复调用不会重复自动订阅、不会重复发状态。
    void handleConnected();

    /// 主会话连接丢失（已建链后掉线）。
    void handleConnectionLost(const std::string& cause);

    /// 主会话建链失败（connect 请求被拒绝或失败）。
    void handleConnectFailed(const std::string& detail);

    /// 报文到达。
    void handleMessage(const std::string& topic, const std::string& payload);

    /// 协议/报文级错误：只更新诊断，**不改变** 主会话连接状态。
    void handleProtocolError(const std::string& detail);

    /// 自动订阅执行次数（测试用）。false→true 转换才自增。
    std::size_t autoSubscribeRunCount() const { return m_autoSubscribeRuns.load(); }

    /// 会话生命周期。
    ///
    /// 回调闸门规则：处于 Stopped 时，**所有** 协议回调一律丢弃，
    /// 因此 stop()/启动失败之后的迟到回调不可能把状态重新置为 connected。
    enum class Lifecycle : int {
        Idle = 0,     ///< 尚未 start；单元测试可直接驱动协议事件入口
        Starting = 1, ///< start() 进行中，等待连接结果
        Running = 2,  ///< 主会话已建立
        Stopped = 3,  ///< 已 stop 或启动失败；迟到回调一律丢弃
    };

    Lifecycle lifecycle() const { return m_lifecycle.load(); }

    /// 会话是否处于 Running（start 成功后至 stop 之前）。
    bool isRunning() const { return m_lifecycle.load() == Lifecycle::Running; }

private:
    void publishSourceStatus(Huayan::Messaging::HyRuntimeSourceState state,
                             const std::string& detail);
    void publishDiagnostic(const std::string& detail);
    void settleConnect(bool succeeded, const std::string& detail);
    void applySubscriptions();
    void destroyHandle();
    void failStart(const std::string& detail, std::string* error);
    bool callbacksAccepted() const { return m_lifecycle.load() != Lifecycle::Stopped; }

    Huayan::Messaging::HyEmbeddedBus* m_bus = nullptr;
    HyMqttAdapterConfig m_config;

    /// paho MQTTAsync 句柄；以不透明指针持有，避免头文件泄漏协议类型。
    void* m_handle = nullptr;

    /// 会话生命周期闸门：Stopped 之后的迟到回调一律被丢弃。
    std::atomic<Lifecycle> m_lifecycle{Lifecycle::Idle};
    std::atomic<bool> m_connected{false};
    std::atomic<std::size_t> m_autoSubscribeRuns{0};

    mutable std::mutex m_connectMutex;
    std::condition_variable m_connectCv;
    bool m_connectSettled = false;
    bool m_connectSucceeded = false;
    std::string m_connectDetail;
};

} // namespace Huayan::Adapters::Mqtt
