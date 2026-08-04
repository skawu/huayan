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
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>

namespace Huayan::Messaging {
class HyEmbeddedBus;
}

namespace Huayan::Adapters::Mqtt {

class HyPahoMqttAdapter;

/// 传给 paho 回调的上下文（Issue #1188 P0-1）。
///
/// 每个 start() 都会递增 generation；回调必须携带注册时的 generation，
/// 进入回调时校验 `generation == 当前代`，旧代回调一律丢弃。
/// 对象由 Adapter 持有（不随句柄销毁），stop 等待所有已进入回调退出后，
/// 才允许销毁句柄或复用本上下文。
struct CallbackContext {
    HyPahoMqttAdapter* adapter = nullptr;
    std::uint64_t generation = 0;
};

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
    //
    // 所有入口必须携带 **注册时的 generation**：回调在开始处理前校验
    // generation == 当前代，旧代回调被丢弃，不能 settle 或污染新一代会话。

    /// 主会话连接成功。幂等：重复调用不会重复自动订阅、不会重复发状态。
    void handleConnected(std::uint64_t generation);

    /// 主会话连接丢失（已建链后掉线）。
    void handleConnectionLost(std::uint64_t generation, const std::string& cause);

    /// 主会话建链失败（connect 请求被拒绝或失败）。
    void handleConnectFailed(std::uint64_t generation, const std::string& detail);

    /// 报文到达。
    void handleMessage(std::uint64_t generation,
                       const std::string& topic,
                       const std::string& payload);

    /// 协议/报文级错误：只更新诊断，**不改变** 主会话连接状态。
    void handleProtocolError(std::uint64_t generation, const std::string& detail);

    // ── 测试钩子（生产不设置，无影响）─────────────────────────────
    // 用于确定性并发测试：回调**通过接纳闸门后**、处理开始前调用
    // onCallbackEntered；处理结束、离开闸门前调用 onCallbackLeaving。
    // 测试借此用 latch/barrier 控制“回调已通过接纳但尚未完成”，
    // 从而在不依赖概率的前提下验证 stop 等待与句柄安全。
    std::function<void()> onCallbackEntered;
    std::function<void()> onCallbackLeaving;

    /// 自动订阅执行次数（测试用）。false→true 转换才自增。
    std::size_t autoSubscribeRunCount() const { return m_autoSubscribeRuns.load(); }

    /// 当前会话代（测试用）。
    std::uint64_t currentGeneration() const;

    /// 当前已进入、尚未退出的回调数（测试用）。
    std::uint64_t inflightCallbackCount() const;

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
    // ── 回调接纳与代际同步（Issue #1188 P0-1）─────────────────────
    //
    // 由 `m_sessionMutex` 保护的会话状态（句柄、代、回调接纳、活跃回调数）
    // 是所有协议回调与 stop/failStart 之间的唯一同步点：
    //   * 回调进入：锁内校验 lifecycle != Stopped 且 generation == 当前代，
    //     通过后 in-flight++，随后在锁外执行处理（in-flight 保护句柄不被销毁）；
    //   * stop/failStart：锁内关闭当前代（lifecycle=Stopped、++generation），
    //     等待 in-flight 归零，之后才销毁句柄；
    //   * 旧代回调（generation 不匹配）在锁内被直接丢弃，
    //     不可能 settle 或污染新一代 start。
    bool beginCallback(std::uint64_t generation);
    void endCallback();

    void publishSourceStatus(Huayan::Messaging::HyRuntimeSourceState state,
                             const std::string& detail);
    void publishDiagnostic(const std::string& detail);
    void settleConnect(bool succeeded, const std::string& detail);
    void applySubscriptions();
    void failStart(const std::string& detail, std::string* error);

    Huayan::Messaging::HyEmbeddedBus* m_bus = nullptr;
    HyMqttAdapterConfig m_config;

    /// 传给 paho 的上下文（含 generation）。由本对象持有。
    CallbackContext m_callbackContext;

    /// 保护 m_handle / m_generation / m_inFlightCallbacks 及生命周期转换。
    mutable std::mutex m_sessionMutex;
    std::condition_variable m_sessionCv;
    std::uint64_t m_generation = 0;
    std::uint64_t m_inFlightCallbacks = 0;

    /// paho MQTTAsync 句柄；以不透明指针持有，避免头文件泄漏协议类型。
    /// 读写由 m_sessionMutex 保护；销毁前必须等待 in-flight 归零。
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
