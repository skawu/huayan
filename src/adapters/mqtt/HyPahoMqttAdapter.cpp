#include "HyPahoMqttAdapter.h"

#include "HyMqttPayloadCodec.h"

#include "../../messaging/bus/HyEmbeddedBus.h"

// 本文件使用 MQTTAsync_* 异步 API：构建系统必须链接 paho-mqtt3a /
// paho-mqtt3a-static，链接同步的 paho-mqtt3c 会导致未定义符号。
#include <MQTTAsync.h>

#include <chrono>
#include <cstring>

namespace Huayan::Adapters::Mqtt {
namespace {

using Huayan::Messaging::HyRuntimeSourceState;

std::string describeRc(int rc)
{
    switch (rc) {
    case MQTTASYNC_SUCCESS:
        return "成功";
    case MQTTASYNC_FAILURE:
        return "paho 通用失败";
    case MQTTASYNC_DISCONNECTED:
        return "MQTT 会话未连接";
    case MQTTASYNC_BAD_UTF8_STRING:
        return "主题或报文不是合法 UTF-8";
    case MQTTASYNC_NULL_PARAMETER:
        return "paho 参数为空";
    case MQTTASYNC_BAD_STRUCTURE:
        return "paho 结构体版本不匹配";
    case MQTTASYNC_MAX_BUFFERED_MESSAGES:
        return "待发送队列已满";
    default:
        break;
    }
    return "paho 返回码 " + std::to_string(rc);
}

void setError(std::string* error, std::string text)
{
    if (error != nullptr) {
        *error = std::move(text);
    }
}

// ── paho C 回调（内部包装）──────────────────────────────────────
//
// 所有回调 context 都是 CallbackContext*（每代独立，generation 不可变）。
// 回调进入 Adapter 前先原子加载 ctx->adapter（Adapter 析构前已置 null），
// 再携带 ctx->generation 进入 handleXxx；beginCallback 校验
// `generation == 当前代`，旧代回调一律丢弃，不能 settle 或污染新一代会话。
//
// connected/lost 的包装入口是公开静态方法（dispatchConnected /
// dispatchConnectionLost），供 paho 注册与测试共用；message/success/failure
// 因参数含 paho 类型，保持在匿名 namespace。

int onMessageArrivedCb(void* context, char* topicName, int topicLen, MQTTAsync_message* message)
{
    auto* ctx = static_cast<CallbackContext*>(context);
    auto* adapter = ctx != nullptr ? ctx->adapter.load() : nullptr;
    if (adapter != nullptr && topicName != nullptr && message != nullptr) {
        const std::size_t nameLength =
            topicLen > 0 ? static_cast<std::size_t>(topicLen) : std::strlen(topicName);
        const std::string topic(topicName, nameLength);

        const std::size_t payloadLength =
            message->payloadlen > 0 ? static_cast<std::size_t>(message->payloadlen) : 0U;
        const std::string payload(static_cast<const char*>(message->payload), payloadLength);

        adapter->handleMessage(ctx->generation, topic, payload);
    }

    MQTTAsync_freeMessage(&message);
    MQTTAsync_free(topicName);
    return 1;
}

void onConnectSuccessCb(void* context, MQTTAsync_successData* /*response*/)
{
    auto* ctx = static_cast<CallbackContext*>(context);
    auto* adapter = ctx != nullptr ? ctx->adapter.load() : nullptr;
    if (adapter != nullptr) {
        adapter->handleConnected(ctx->generation);
    }
}

void onConnectFailureCb(void* context, MQTTAsync_failureData* response)
{
    auto* ctx = static_cast<CallbackContext*>(context);
    auto* adapter = ctx != nullptr ? ctx->adapter.load() : nullptr;
    if (adapter == nullptr) {
        return;
    }

    std::string detail = "连接 Broker 失败";
    if (response != nullptr) {
        detail += "（" + describeRc(response->code);
        if (response->message != nullptr) {
            detail += ": ";
            detail += response->message;
        }
        detail += "）";
    }
    adapter->handleConnectFailed(ctx->generation, detail);
}

} // namespace

void HyPahoMqttAdapter::dispatchConnected(void* context, char* cause)
{
    auto* ctx = static_cast<CallbackContext*>(context);
    auto* adapter = ctx != nullptr ? ctx->adapter.load() : nullptr;
    if (adapter == nullptr) {
        return;
    }
    (void)cause;
    // 与 connectOptions.onSuccess 可能同时触发；handleConnected() 幂等。
    adapter->handleConnected(ctx->generation);
}

void HyPahoMqttAdapter::dispatchConnectionLost(void* context, char* cause)
{
    auto* ctx = static_cast<CallbackContext*>(context);
    auto* adapter = ctx != nullptr ? ctx->adapter.load() : nullptr;
    if (adapter == nullptr) {
        return;
    }
    adapter->handleConnectionLost(
        ctx->generation, cause != nullptr ? std::string(cause) : std::string("连接丢失"));
}

HyPahoMqttAdapter::HyPahoMqttAdapter(Huayan::Messaging::HyEmbeddedBus* bus,
                                     HyMqttAdapterConfig config)
    : m_bus(bus)
    , m_config(std::move(config))
{
}

HyPahoMqttAdapter::~HyPahoMqttAdapter()
{
    // 先使所有 context 失效（原子置 null），旧/进行中的回调不再能访问本对象；
    // 随后 stop 等待回调与操作归零并销毁句柄；contexts 随成员析构最后释放。
    for (auto& ctx : m_contexts) {
        if (ctx) {
            ctx->adapter.store(nullptr);
        }
    }
    stop();
}

std::string HyPahoMqttAdapter::protocolDiagnosticSource() const
{
    return m_config.sourceName + "/protocol";
}

std::uint64_t HyPahoMqttAdapter::currentGeneration() const
{
    std::lock_guard<std::mutex> lock(m_sessionMutex);
    return m_generation;
}

std::uint64_t HyPahoMqttAdapter::inflightCallbackCount() const
{
    std::lock_guard<std::mutex> lock(m_sessionMutex);
    return m_inFlightCallbacks;
}

std::uint64_t HyPahoMqttAdapter::inflightOperationCount() const
{
    std::lock_guard<std::mutex> lock(m_sessionMutex);
    return m_inFlightOperations;
}

const CallbackContext* HyPahoMqttAdapter::currentContext() const
{
    std::lock_guard<std::mutex> lock(m_sessionMutex);
    if (m_contexts.empty()) {
        return nullptr;
    }
    return m_contexts.back().get();
}

// ── 回调接纳与代际同步（Issue #1188 P0-1）───────────────────────

bool HyPahoMqttAdapter::beginCallback(std::uint64_t generation)
{
    std::lock_guard<std::mutex> lock(m_sessionMutex);
    if (m_lifecycle.load() == Lifecycle::Stopped) {
        // 闸门已关闭：stop()/启动失败之后的迟到回调一律丢弃。
        return false;
    }
    if (generation != m_generation) {
        // 旧代回调：不得 settle 或污染新一代会话。
        return false;
    }
    ++m_inFlightCallbacks;
    return true;
}

void HyPahoMqttAdapter::endCallback()
{
    {
        std::lock_guard<std::mutex> lock(m_sessionMutex);
        if (m_inFlightCallbacks > 0) {
            --m_inFlightCallbacks;
        }
    }
    m_sessionCv.notify_all();
}

// ── 会话生命周期 ────────────────────────────────────────────────

void HyPahoMqttAdapter::failStart(const std::string& detail, std::string* error)
{
    setError(error, detail);

    void* handleToDestroy = nullptr;
    {
        std::unique_lock<std::mutex> lock(m_sessionMutex);
        // 先关闭回调闸门、关闭当前代并取消 start operation：销毁过程中的
        // 迟到回调与进行中操作全部被排除。
        m_lifecycle.store(Lifecycle::Stopped);
        ++m_generation;
        m_startPending = false;
        m_connected.store(false);
        // 等待已进入回调与已登记操作归零，之后才允许销毁句柄。
        m_sessionCv.wait(lock, [this] {
            return m_inFlightCallbacks == 0 && m_inFlightOperations == 0;
        });
        handleToDestroy = m_handle;
        m_handle = nullptr;
    }

    if (handleToDestroy != nullptr) {
        auto handle = static_cast<MQTTAsync>(handleToDestroy);
        MQTTAsync_destroy(&handle);
    }
    publishSourceStatus(HyRuntimeSourceState::Error, detail);
}

bool HyPahoMqttAdapter::start(std::string* error)
{
    {
        std::lock_guard<std::mutex> lock(m_sessionMutex);
        const Lifecycle current = m_lifecycle.load();
        if (current == Lifecycle::Starting || current == Lifecycle::Running
            || m_handle != nullptr || m_startPending) {
            setError(error, "MQTT 会话已启动");
            return false;
        }
    }
    if (m_config.brokerUri.empty()) {
        const std::string detail = "MQTT Broker 地址为空";
        setError(error, detail);
        publishSourceStatus(HyRuntimeSourceState::Error, detail);
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(m_connectMutex);
        m_connectSettled = false;
        m_connectSucceeded = false;
        m_connectDetail.clear();
    }

    // ── 阶段1（锁内）：占用 generation、进入 Starting、登记 start operation ──
    // 必须在 MQTTAsync_create 之前完成，使并发 stop() 能够取消本次 start。
    std::uint64_t gen = 0;
    {
        std::lock_guard<std::mutex> lock(m_sessionMutex);
        ++m_generation;
        gen = m_generation;
        m_lifecycle.store(Lifecycle::Starting);
        m_connected.store(false);
        m_autoSubscribeRuns.store(0);
        m_startPending = true;
    }

    // 测试钩子（锁外）：让 start 停在“已占用代、尚未 create”。
    if (onCreateEntered) {
        onCreateEntered();
    }

    // ── 阶段2（锁外）：MQTTAsync_create ──
    MQTTAsync handle = nullptr;
    int rc = MQTTAsync_create(&handle,
                              m_config.brokerUri.c_str(),
                              m_config.clientId.c_str(),
                              MQTTCLIENT_PERSISTENCE_NONE,
                              nullptr);
    if (rc != MQTTASYNC_SUCCESS || handle == nullptr) {
        failStart("创建 MQTT 客户端失败: " + describeRc(rc), error);
        return false;
    }

    // ── 阶段3a（锁内）：核对是否被 stop 取消；未取消则建立会话状态并登记
    //    operation lease（保护 handle 不被 stop 在 setCallbacks/connect 期间销毁）──
    // setCallbacks/setConnected/connect 移到**锁外**执行：MQTTAsync_connect 会
    // 启动 paho 内部线程并加内部锁，若在持 m_sessionMutex 时调用，会与 paho
    // 线程回调（beginCallback 拿 m_sessionMutex）形成潜在锁序反转（TSAN
    // lock-order-inversion）。handle 由 operation lease 保护，stop/failStart
    // 必须等待 operation 归零后才能销毁。
    bool cancelled = false;
    std::string stageError;
    CallbackContext* ctxRaw = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_sessionMutex);
        if (!m_startPending || m_lifecycle.load() != Lifecycle::Starting
            || gen != m_generation) {
            // 被 stop/failStart 取消：不注册回调、不 connect。
            cancelled = true;
            stageError = "MQTT 会话已停止";
        } else {
            // 每代独立 context：generation 在构造后不可变。
            auto ctx = std::make_unique<CallbackContext>();
            ctx->adapter.store(this);
            ctx->generation = gen;
            ctxRaw = ctx.get();
            m_contexts.push_back(std::move(ctx));

            m_handle = handle;
            ++m_inFlightOperations;
        }
    }

    if (cancelled) {
        MQTTAsync_destroy(&handle);
        setError(error, stageError);
        return false;
    }

    // ── 阶段3b（锁外）：注册回调并发起 connect（operation lease 保护 handle）──
    int setRc = MQTTAsync_setCallbacks(handle, ctxRaw,
                                       &dispatchConnectionLost,
                                       &onMessageArrivedCb,
                                       nullptr);
    if (setRc != MQTTASYNC_SUCCESS) {
        stageError = "注册 MQTT 回调失败: " + describeRc(setRc);
    } else {
        // 自动重连由 Adapter 持有，Qt 投影层不得再实现任何重试。
        setRc = MQTTAsync_setConnected(handle, ctxRaw, &dispatchConnected);
        if (setRc != MQTTASYNC_SUCCESS) {
            stageError = "注册 MQTT 重连回调失败: " + describeRc(setRc);
        } else {
            MQTTAsync_connectOptions options = MQTTAsync_connectOptions_initializer;
            options.keepAliveInterval = m_config.keepAliveSeconds;
            options.cleansession = m_config.cleanSession ? 1 : 0;
            options.automaticReconnect = m_config.automaticReconnect ? 1 : 0;
            options.minRetryInterval = 1;
            options.maxRetryInterval = 30;
            options.context = ctxRaw;
            options.onSuccess = &onConnectSuccessCb;
            options.onFailure = &onConnectFailureCb;

            const int connectRc = MQTTAsync_connect(handle, &options);
            if (connectRc != MQTTASYNC_SUCCESS) {
                stageError = "发起 MQTT 连接失败: " + describeRc(connectRc);
            }
        }
    }

    // ── 阶段3c（锁内）：归还 operation；若失败或被 stop 取消则取回并销毁句柄 ──
    bool connectIssued = false;
    void* handleToDestroy = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_sessionMutex);
        if (m_inFlightOperations > 0) {
            --m_inFlightOperations;
        }
        m_sessionCv.notify_all();

        if (stageError.empty()
            && m_startPending
            && m_lifecycle.load() == Lifecycle::Starting
            && gen == m_generation) {
            connectIssued = true;
            m_startPending = false;
        } else {
            // 注册/connect 失败，或 stop 已并发取消（lifecycle != Starting）：
            // 取回 handle 由本函数销毁（stop 在等 operation 归零，不会碰）。
            handleToDestroy = m_handle;
            m_handle = nullptr;
            if (stageError.empty()) {
                stageError = "MQTT 会话已停止";
            }
        }
    }

    if (handleToDestroy != nullptr) {
        auto handleToDestroyRaw = static_cast<MQTTAsync>(handleToDestroy);
        MQTTAsync_destroy(&handleToDestroyRaw);
    }

    if (!connectIssued) {
        setError(error, stageError);
        publishSourceStatus(HyRuntimeSourceState::Error, stageError);
        return false;
    }

    // ── 阶段4（锁外）：等待 connect settle ──
    bool succeeded = false;
    std::string detail;
    {
        std::unique_lock<std::mutex> lock(m_connectMutex);
        const bool settled = m_connectCv.wait_for(
            lock,
            std::chrono::milliseconds(m_config.connectTimeoutMs),
            [this] { return m_connectSettled; });

        if (!settled) {
            detail = "连接 Broker 超时（" + std::to_string(m_config.connectTimeoutMs) + " ms）";
        } else {
            succeeded = m_connectSucceeded;
            detail = m_connectDetail;
        }
    }

    if (!succeeded) {
        // 超时/失败：关闭闸门并销毁句柄，之后的迟到回调不得再置 connected。
        failStart(detail, error);
        return false;
    }

    return true;
}

void HyPahoMqttAdapter::stop()
{
    void* handleToDestroy = nullptr;
    {
        std::unique_lock<std::mutex> lock(m_sessionMutex);
        // 先关闭回调闸门、关闭当前代并取消 start operation：此后所有回调与
        // 新操作都被丢弃/拒绝，不会翻转连接状态。
        const Lifecycle previous = m_lifecycle.exchange(Lifecycle::Stopped);
        ++m_generation;
        m_startPending = false;

        // 唤醒可能仍在等待的 start()，避免 stop 与 start 竞争时挂死。
        if (previous == Lifecycle::Starting || previous == Lifecycle::Running) {
            settleConnect(false, "MQTT 会话已停止");
        }

        // 等待已进入回调与已登记操作均归零，之后才允许销毁句柄。
        m_sessionCv.wait(lock, [this] {
            return m_inFlightCallbacks == 0 && m_inFlightOperations == 0;
        });
        handleToDestroy = m_handle;
        m_handle = nullptr;
    }

    if (handleToDestroy != nullptr) {
        auto handle = static_cast<MQTTAsync>(handleToDestroy);
        if (MQTTAsync_isConnected(handle) != 0) {
            MQTTAsync_disconnectOptions options = MQTTAsync_disconnectOptions_initializer;
            options.timeout = 200;
            MQTTAsync_disconnect(handle, &options);
        }
        MQTTAsync_destroy(&handle);
    }

    if (m_connected.exchange(false)) {
        publishSourceStatus(HyRuntimeSourceState::Disconnected, {});
    }
}

bool HyPahoMqttAdapter::isConnected() const
{
    return m_connected.load();
}

bool HyPahoMqttAdapter::isReady() const
{
    return isConnected();
}

// ── 会话操作租约（Issue #1188 P1）───────────────────────────────
//
// subscribe/publish 不得持 m_sessionMutex 调用 Paho，也不得在锁内发布
// Bus 诊断（listener 可能同步回调 stop/命令路径造成锁重入死锁）。做法：
//   1. 锁内验证 generation/handle/connected，operation-in-flight 加一，
//      取得稳定句柄（stop/failStart 需等 operation 归零才能销毁）；
//   2. 解锁后调用 MQTTAsync_subscribe/send；
//   3. operation-in-flight 减一并通知；
//   4. 失败诊断在锁外发布。

bool HyPahoMqttAdapter::subscribe(const std::string& topicFilter, std::string* error)
{
    if (topicFilter.empty()) {
        setError(error, "订阅主题为空");
        return false;
    }

    void* handle = nullptr;
    {
        std::unique_lock<std::mutex> lock(m_sessionMutex);
        if (m_handle == nullptr || !m_connected.load()) {
            setError(error, "MQTT 会话未连接，订阅被拒绝");
            return false;
        }
        ++m_inFlightOperations;
        handle = m_handle;
    }

    MQTTAsync_responseOptions options = MQTTAsync_responseOptions_initializer;
    const int rc = MQTTAsync_subscribe(static_cast<MQTTAsync>(handle),
                                       topicFilter.c_str(),
                                       m_config.qos,
                                       &options);

    {
        std::unique_lock<std::mutex> lock(m_sessionMutex);
        if (m_inFlightOperations > 0) {
            --m_inFlightOperations;
        }
    }
    m_sessionCv.notify_all();

    if (rc != MQTTASYNC_SUCCESS) {
        const std::string detail = "订阅 " + topicFilter + " 失败: " + describeRc(rc);
        setError(error, detail);
        publishDiagnostic(detail);
        return false;
    }
    return true;
}

bool HyPahoMqttAdapter::publish(const std::string& topic,
                                const std::string& payload,
                                std::string* error)
{
    if (topic.empty()) {
        setError(error, "发布主题为空");
        return false;
    }

    void* handle = nullptr;
    {
        std::unique_lock<std::mutex> lock(m_sessionMutex);
        if (m_handle == nullptr || !m_connected.load()) {
            setError(error, "MQTT 会话未连接，发布被拒绝");
            return false;
        }
        ++m_inFlightOperations;
        handle = m_handle;
    }

    MQTTAsync_responseOptions options = MQTTAsync_responseOptions_initializer;
    const int rc = MQTTAsync_send(static_cast<MQTTAsync>(handle),
                                  topic.c_str(),
                                  static_cast<int>(payload.size()),
                                  payload.data(),
                                  m_config.qos,
                                  0,
                                  &options);

    {
        std::unique_lock<std::mutex> lock(m_sessionMutex);
        if (m_inFlightOperations > 0) {
            --m_inFlightOperations;
        }
    }
    m_sessionCv.notify_all();

    if (rc != MQTTASYNC_SUCCESS) {
        const std::string detail = "发布 " + topic + " 失败: " + describeRc(rc);
        setError(error, detail);
        publishDiagnostic(detail);
        return false;
    }
    return true;
}

bool HyPahoMqttAdapter::writeTag(const std::string& tagPath, double value, std::string* error)
{
    if (tagPath.empty()) {
        setError(error, "Tag 路径为空");
        return false;
    }

    const std::string topic = Huayan::Messaging::tagTopicFor(tagPath);
    const std::string payload =
        encodeTagCommand(value, Huayan::Messaging::nowMillisSinceEpoch());
    if (payload.empty()) {
        // 失败关闭：非有限数值绝不下发。
        const std::string detail = "写 Tag 被拒绝，数值非法（NaN/Inf）: " + tagPath;
        setError(error, detail);
        publishDiagnostic(detail);
        return false;
    }
    return publish(topic, payload, error);
}

bool HyPahoMqttAdapter::observeTag(const std::string& tagPath, std::string* error)
{
    if (tagPath.empty()) {
        setError(error, "Tag 路径为空");
        return false;
    }
    return subscribe(Huayan::Messaging::tagTopicFor(tagPath), error);
}

// ── 协议事件 ───────────────────────────────────────────────────

void HyPahoMqttAdapter::handleConnected(std::uint64_t generation)
{
    // stop()/启动失败之后的迟到回调、旧代回调必须被丢弃，
    // 不得把状态重新置为 connected 或 settle 新一代会话。
    if (!beginCallback(generation)) {
        return;
    }
    if (onCallbackEntered) {
        onCallbackEntered();
    }

    settleConnect(true, {});

    // 幂等：onSuccess 与 setConnected 可能同时到达，只有 false→true 才动作。
    if (m_connected.exchange(true)) {
        if (onCallbackLeaving) {
            onCallbackLeaving();
        }
        endCallback();
        return;
    }

    // 仅在闸门仍开启时提升生命周期，避免与并发 stop() 竞争产生状态反转。
    Lifecycle expected = Lifecycle::Idle;
    if (!m_lifecycle.compare_exchange_strong(expected, Lifecycle::Running)) {
        expected = Lifecycle::Starting;
        m_lifecycle.compare_exchange_strong(expected, Lifecycle::Running);
    }

    publishSourceStatus(HyRuntimeSourceState::Connected, {});
    m_autoSubscribeRuns.fetch_add(1);
    applySubscriptions();

    if (onCallbackLeaving) {
        onCallbackLeaving();
    }
    endCallback();
}

void HyPahoMqttAdapter::handleConnectionLost(std::uint64_t generation, const std::string& cause)
{
    if (!beginCallback(generation)) {
        return;
    }
    if (onCallbackEntered) {
        onCallbackEntered();
    }

    const std::string detail = cause.empty() ? std::string("连接丢失") : cause;
    settleConnect(false, detail);

    if (m_connected.exchange(false)) {
        publishSourceStatus(HyRuntimeSourceState::Disconnected, detail);
    }

    if (onCallbackLeaving) {
        onCallbackLeaving();
    }
    endCallback();
}

void HyPahoMqttAdapter::handleConnectFailed(std::uint64_t generation, const std::string& detail)
{
    if (!beginCallback(generation)) {
        return;
    }
    if (onCallbackEntered) {
        onCallbackEntered();
    }

    settleConnect(false, detail);
    m_connected.store(false);
    publishSourceStatus(HyRuntimeSourceState::Error, detail);

    if (onCallbackLeaving) {
        onCallbackLeaving();
    }
    endCallback();
}

void HyPahoMqttAdapter::handleProtocolError(std::uint64_t generation, const std::string& detail)
{
    if (!beginCallback(generation)) {
        return;
    }
    if (onCallbackEntered) {
        onCallbackEntered();
    }

    // 协议/报文错误只写诊断来源，绝不改变主会话连接状态（Issue #1188）。
    publishDiagnostic(detail);

    if (onCallbackLeaving) {
        onCallbackLeaving();
    }
    endCallback();
}

void HyPahoMqttAdapter::handleMessage(std::uint64_t generation,
                                      const std::string& topic,
                                      const std::string& payload)
{
    if (!beginCallback(generation)) {
        return;
    }
    if (onCallbackEntered) {
        onCallbackEntered();
    }

    if (m_bus != nullptr) {
        std::string error;

        switch (classifyTopic(topic)) {
        case HyMqttTopicClass::SourceStatus: {
            Huayan::Messaging::HyRuntimeSourceStatus status;
            if (decodeSourceStatus(topic, payload, &status, &error)) {
                m_bus->publish(Huayan::Messaging::makeSourceStatusMessage(status));
            } else {
                publishDiagnostic(error);
            }
            break;
        }
        case HyMqttTopicClass::TagData: {
            Huayan::Messaging::HyRuntimeTagSample sample;
            if (decodeTagSample(topic, payload, m_config.sourceName, &sample, &error)) {
                m_bus->publish(Huayan::Messaging::makeTagSampleMessage(sample));
            } else {
                publishDiagnostic(error);
            }
            break;
        }
        case HyMqttTopicClass::UnsupportedEncoding:
            // Sparkplug B 等二进制编码：明确拒绝，不得按 JSON 解析。
            publishDiagnostic("不支持的编码/协议: Sparkplug B（spBv1.0/）为 protobuf 二进制载荷，"
                              "Huayan 当前不支持，已丢弃: "
                              + topic);
            break;
        case HyMqttTopicClass::Unknown:
            publishDiagnostic("收到未知命名空间报文，已丢弃: " + topic);
            break;
        }
    }

    if (onCallbackLeaving) {
        onCallbackLeaving();
    }
    endCallback();
}

// ── 内部实现 ───────────────────────────────────────────────────

void HyPahoMqttAdapter::publishSourceStatus(HyRuntimeSourceState state, const std::string& detail)
{
    if (m_bus == nullptr) {
        return;
    }

    Huayan::Messaging::HyRuntimeSourceStatus status;
    status.source = m_config.sourceName;
    status.kind = "mqtt";
    // Issue #1188 P0-2：Adapter 的 connect/lost/fail/stop 会话回调
    // 是唯一有权改变 Runtime 连接状态的权威来源。
    status.authority = Huayan::Messaging::HyRuntimeSourceAuthority::Session;
    status.state = state;
    status.detail = detail;
    status.timestampMs = Huayan::Messaging::nowMillisSinceEpoch();
    m_bus->publish(Huayan::Messaging::makeSourceStatusMessage(status));
}

void HyPahoMqttAdapter::publishDiagnostic(const std::string& detail)
{
    if (m_bus == nullptr || detail.empty()) {
        return;
    }

    // 协议/报文错误单独成一条诊断来源：既不静默吞掉，也不污染连接状态。
    // kind 使用 "protocol"，authority 固定 ProtocolDiagnostic，
    // 使投影层可以按“非会话来源”过滤。
    Huayan::Messaging::HyRuntimeSourceStatus status;
    status.source = protocolDiagnosticSource();
    status.kind = "protocol";
    status.authority = Huayan::Messaging::HyRuntimeSourceAuthority::ProtocolDiagnostic;
    status.state = HyRuntimeSourceState::Error;
    status.detail = detail;
    status.timestampMs = Huayan::Messaging::nowMillisSinceEpoch();
    m_bus->publish(Huayan::Messaging::makeSourceStatusMessage(status));
}

void HyPahoMqttAdapter::settleConnect(bool succeeded, const std::string& detail)
{
    {
        std::lock_guard<std::mutex> lock(m_connectMutex);
        m_connectSettled = true;
        m_connectSucceeded = succeeded;
        m_connectDetail = detail;
    }
    m_connectCv.notify_all();
}

void HyPahoMqttAdapter::applySubscriptions()
{
    for (const std::string& filter : m_config.subscriptions) {
        std::string error;
        if (!subscribe(filter, &error)) {
            publishDiagnostic(error);
        }
    }
}

} // namespace Huayan::Adapters::Mqtt
