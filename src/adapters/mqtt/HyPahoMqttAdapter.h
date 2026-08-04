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
///
/// 代际与并发安全（Issue #1188 P0-1/P0-2/P1）：
/// - 每次 start() 创建**独立且 generation 不可变**的 CallbackContext；
///   旧会话 context 不得被新会话复用或覆盖，旧句柄迟到回调永远携带旧 generation，
///   在 beginCallback 中被丢弃；
/// - context.adapter 为原子指针：Adapter 析构前先使其失效，再完成句柄销毁与释放，
///   杜绝“回调使用已析构 Adapter”；
/// - start() 在 MQTTAsync_create 之前于锁内占用 generation 并进入 Starting，
///   create 返回后再次核对是否被 stop 取消；被取消则销毁新建句柄、不注册回调、
///   不发起 connect，start 明确失败，stop 返回后不会再次恢复 Starting/Running；
/// - subscribe/publish 采用**会话操作租约**：锁内验证并登记 operation-in-flight、
///   取得稳定句柄，解锁后调用 Paho，结束后归还；stop/failStart 等待回调与操作
///   均归零后才销毁句柄；诊断发布一律在锁外进行，避免 Bus listener 同步回调
///   造成锁重入死锁。

#include "HyMqttAdapterConfig.h"
#include "IHyMqttSession.h"

#include "../../messaging/ports/HyRuntimeContracts.h"
#include "../../messaging/ports/IHyRuntimeCommandPort.h"

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace Huayan::Messaging {
class HyEmbeddedBus;
}

namespace Huayan::Adapters::Mqtt {

class HyPahoMqttAdapter;

/// 传给 paho 回调的上下文（Issue #1188 P0-1）。
///
/// 每个 start() 创建**独立**实例，`generation` 在构造后**不可变**——
/// 旧会话 context 永远不会被新会话覆盖，因此旧句柄的迟到回调始终携带旧代
/// generation，在 beginCallback 中被丢弃。`adapter` 为原子指针：Adapter 析构
/// 前先置 null 使 context 失效，杜绝回调访问已析构对象。
struct CallbackContext {
    /// 持有本 context 的 Adapter；Adapter 析构前置 null。
    std::atomic<HyPahoMqttAdapter*> adapter{nullptr};
    /// 注册时所在的会话代（不可变）。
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

    // ── 真实回调包装入口（paho 注册与测试共用）──────────────────
    // 从匿名 namespace 提到公开静态方法：测试可以“保存第一代 context 指针，
    // 开启第二代后通过第一代 context 走真实回调路径”验证旧代丢弃，
    // 而不是直接把 firstGen 整数传给 handler。
    static void dispatchConnected(void* context, char* cause);
    static void dispatchConnectionLost(void* context, char* cause);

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
    // 用于确定性并发测试：
    //   * onCallbackEntered / onCallbackLeaving —— 回调通过接纳闸门后/离开前；
    //   * onCreateEntered —— start() 已在锁内占用 generation 并进入 Starting，
    //     在调用 MQTTAsync_create 之前（锁外）调用；测试借此让 start 停在
    //     “已占用代、尚未 create”，再并发执行 stop 验证取消语义。
    std::function<void()> onCallbackEntered;
    std::function<void()> onCallbackLeaving;
    std::function<void()> onCreateEntered;

    /// 自动订阅执行次数（测试用）。false→true 转换才自增。
    std::size_t autoSubscribeRunCount() const { return m_autoSubscribeRuns.load(); }

    /// 当前会话代（测试用）。
    std::uint64_t currentGeneration() const;

    /// 当前已进入、尚未退出的回调数（测试用）。
    std::uint64_t inflightCallbackCount() const;

    /// 当前已登记、尚未归还的会话操作数（测试用）。
    std::uint64_t inflightOperationCount() const;

    /// 当前代的 CallbackContext 指针（测试用）。
    const CallbackContext* currentContext() const;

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
    // 由 `m_sessionMutex` 保护的会话状态（句柄、代、回调接纳、活跃回调/操作数）
    // 是所有协议回调、会话操作与 stop/failStart 之间的唯一同步点：
    //   * 回调进入：锁内校验 lifecycle != Stopped 且 generation == 当前代，
    //     通过后 in-flight++，随后在锁外执行处理（in-flight 保护句柄不被销毁）；
    //   * 会话操作（subscribe/publish）：锁内验证并登记 operation-in-flight、
    //     取得稳定句柄，锁外调用 Paho，结束后归还；
    //   * stop/failStart：锁内关闭当前代（lifecycle=Stopped、++generation、
    //     取消 m_startPending），等待回调与操作均归零，之后才销毁句柄；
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

    /// 每代独立 CallbackContext（generation 不可变；adapter 原子可失效）。
    /// 生命周期覆盖对应 MQTTAsync handle 的销毁。
    std::vector<std::unique_ptr<CallbackContext>> m_contexts;

    /// 保护 m_handle / m_generation / m_inFlightCallbacks / m_inFlightOperations
    /// / m_startPending 及生命周期转换。
    mutable std::mutex m_sessionMutex;
    std::condition_variable m_sessionCv;
    std::uint64_t m_generation = 0;
    std::uint64_t m_inFlightCallbacks = 0;
    std::uint64_t m_inFlightOperations = 0;
    /// 本次 start operation 是否仍在进行（create/connect 完成前为 true）。
    /// stop/failStart 置 false 以取消；create 返回后据此判断是否被取消。
    bool m_startPending = false;

    /// paho MQTTAsync 句柄；以不透明指针持有，避免头文件泄漏协议类型。
    /// 读写由 m_sessionMutex 保护；销毁前必须等待回调与操作均归零。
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
