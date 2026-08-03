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

// ── paho C 回调 ────────────────────────────────────────────────

void onConnectedCb(void* context, char* cause)
{
    auto* adapter = static_cast<HyPahoMqttAdapter*>(context);
    if (adapter == nullptr) {
        return;
    }
    (void)cause;
    // 与 connectOptions.onSuccess 可能同时触发；handleConnected() 幂等。
    adapter->handleConnected();
}

void onConnectionLostCb(void* context, char* cause)
{
    auto* adapter = static_cast<HyPahoMqttAdapter*>(context);
    if (adapter == nullptr) {
        return;
    }
    adapter->handleConnectionLost(cause != nullptr ? std::string(cause) : std::string("连接丢失"));
}

int onMessageArrivedCb(void* context, char* topicName, int topicLen, MQTTAsync_message* message)
{
    auto* adapter = static_cast<HyPahoMqttAdapter*>(context);
    if (adapter != nullptr && topicName != nullptr && message != nullptr) {
        const std::size_t nameLength =
            topicLen > 0 ? static_cast<std::size_t>(topicLen) : std::strlen(topicName);
        const std::string topic(topicName, nameLength);

        const std::size_t payloadLength =
            message->payloadlen > 0 ? static_cast<std::size_t>(message->payloadlen) : 0U;
        const std::string payload(static_cast<const char*>(message->payload), payloadLength);

        adapter->handleMessage(topic, payload);
    }

    MQTTAsync_freeMessage(&message);
    MQTTAsync_free(topicName);
    return 1;
}

void onConnectSuccessCb(void* context, MQTTAsync_successData* /*response*/)
{
    auto* adapter = static_cast<HyPahoMqttAdapter*>(context);
    if (adapter != nullptr) {
        adapter->handleConnected();
    }
}

void onConnectFailureCb(void* context, MQTTAsync_failureData* response)
{
    auto* adapter = static_cast<HyPahoMqttAdapter*>(context);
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
    adapter->handleConnectFailed(detail);
}

} // namespace

HyPahoMqttAdapter::HyPahoMqttAdapter(Huayan::Messaging::HyEmbeddedBus* bus,
                                     HyMqttAdapterConfig config)
    : m_bus(bus)
    , m_config(std::move(config))
{
}

HyPahoMqttAdapter::~HyPahoMqttAdapter()
{
    stop();
}

std::string HyPahoMqttAdapter::protocolDiagnosticSource() const
{
    return m_config.sourceName + "/protocol";
}

void HyPahoMqttAdapter::failStart(const std::string& detail, std::string* error)
{
    setError(error, detail);
    // 先关闭回调闸门，确保销毁过程中的迟到回调不会翻转状态。
    m_lifecycle.store(Lifecycle::Stopped);
    m_connected.store(false);
    destroyHandle();
    publishSourceStatus(HyRuntimeSourceState::Error, detail);
}

bool HyPahoMqttAdapter::start(std::string* error)
{
    const Lifecycle current = m_lifecycle.load();
    if (current == Lifecycle::Starting || current == Lifecycle::Running || m_handle != nullptr) {
        setError(error, "MQTT 会话已启动");
        return false;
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
    m_connected.store(false);
    m_autoSubscribeRuns.store(0);
    m_lifecycle.store(Lifecycle::Starting);

    publishSourceStatus(HyRuntimeSourceState::Connecting, {});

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
    m_handle = handle;

    rc = MQTTAsync_setCallbacks(handle, this, onConnectionLostCb, onMessageArrivedCb, nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        failStart("注册 MQTT 回调失败: " + describeRc(rc), error);
        return false;
    }

    // 自动重连由 Adapter 持有，Qt 投影层不得再实现任何重试。
    // 返回码必须检查：注册失败意味着重连后无法恢复订阅，属于明确启动失败。
    rc = MQTTAsync_setConnected(handle, this, onConnectedCb);
    if (rc != MQTTASYNC_SUCCESS) {
        failStart("注册 MQTT 重连回调失败: " + describeRc(rc), error);
        return false;
    }

    MQTTAsync_connectOptions options = MQTTAsync_connectOptions_initializer;
    options.keepAliveInterval = m_config.keepAliveSeconds;
    options.cleansession = m_config.cleanSession ? 1 : 0;
    options.automaticReconnect = m_config.automaticReconnect ? 1 : 0;
    options.minRetryInterval = 1;
    options.maxRetryInterval = 30;
    options.context = this;
    options.onSuccess = onConnectSuccessCb;
    options.onFailure = onConnectFailureCb;

    rc = MQTTAsync_connect(handle, &options);
    if (rc != MQTTASYNC_SUCCESS) {
        failStart("发起 MQTT 连接失败: " + describeRc(rc), error);
        return false;
    }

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
    // 先关闭回调闸门：此后所有回调都被丢弃，不会翻转连接状态。
    const Lifecycle previous = m_lifecycle.exchange(Lifecycle::Stopped);

    // 唤醒可能仍在等待的 start()，避免 stop 与 start 竞争时挂死。
    if (previous == Lifecycle::Starting || previous == Lifecycle::Running) {
        settleConnect(false, "MQTT 会话已停止");
    }

    if (m_handle != nullptr) {
        auto handle = static_cast<MQTTAsync>(m_handle);
        if (MQTTAsync_isConnected(handle) != 0) {
            MQTTAsync_disconnectOptions options = MQTTAsync_disconnectOptions_initializer;
            options.timeout = 200;
            MQTTAsync_disconnect(handle, &options);
        }
        destroyHandle();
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

bool HyPahoMqttAdapter::subscribe(const std::string& topicFilter, std::string* error)
{
    if (topicFilter.empty()) {
        setError(error, "订阅主题为空");
        return false;
    }
    if (m_handle == nullptr || !m_connected.load()) {
        setError(error, "MQTT 会话未连接，订阅被拒绝");
        return false;
    }

    MQTTAsync_responseOptions options = MQTTAsync_responseOptions_initializer;
    const int rc = MQTTAsync_subscribe(static_cast<MQTTAsync>(m_handle),
                                       topicFilter.c_str(),
                                       m_config.qos,
                                       &options);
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
    if (m_handle == nullptr || !m_connected.load()) {
        setError(error, "MQTT 会话未连接，发布被拒绝");
        return false;
    }

    MQTTAsync_responseOptions options = MQTTAsync_responseOptions_initializer;
    const int rc = MQTTAsync_send(static_cast<MQTTAsync>(m_handle),
                                  topic.c_str(),
                                  static_cast<int>(payload.size()),
                                  payload.data(),
                                  m_config.qos,
                                  0,
                                  &options);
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

void HyPahoMqttAdapter::handleConnected()
{
    // stop()/启动失败之后的迟到回调必须被丢弃，不得把状态重新置为 connected。
    if (!callbacksAccepted()) {
        return;
    }

    settleConnect(true, {});

    // 幂等：onSuccess 与 setConnected 可能同时到达，只有 false→true 才动作。
    if (m_connected.exchange(true)) {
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
}

void HyPahoMqttAdapter::handleConnectionLost(const std::string& cause)
{
    if (!callbacksAccepted()) {
        return;
    }

    const std::string detail = cause.empty() ? std::string("连接丢失") : cause;
    settleConnect(false, detail);

    if (m_connected.exchange(false)) {
        publishSourceStatus(HyRuntimeSourceState::Disconnected, detail);
    }
}

void HyPahoMqttAdapter::handleConnectFailed(const std::string& detail)
{
    if (!callbacksAccepted()) {
        return;
    }

    settleConnect(false, detail);
    m_connected.store(false);
    publishSourceStatus(HyRuntimeSourceState::Error, detail);
}

void HyPahoMqttAdapter::handleProtocolError(const std::string& detail)
{
    // 协议/报文错误只写诊断来源，绝不改变主会话连接状态（Issue #1188）。
    publishDiagnostic(detail);
}

void HyPahoMqttAdapter::handleMessage(const std::string& topic, const std::string& payload)
{
    // stop() 之后的迟到报文不得再投影到受控总线。
    if (m_bus == nullptr || !callbacksAccepted()) {
        return;
    }

    std::string error;

    switch (classifyTopic(topic)) {
    case HyMqttTopicClass::SourceStatus: {
        Huayan::Messaging::HyRuntimeSourceStatus status;
        if (decodeSourceStatus(topic, payload, &status, &error)) {
            m_bus->publish(Huayan::Messaging::makeSourceStatusMessage(status));
        } else {
            publishDiagnostic(error);
        }
        return;
    }
    case HyMqttTopicClass::TagData: {
        Huayan::Messaging::HyRuntimeTagSample sample;
        if (decodeTagSample(topic, payload, m_config.sourceName, &sample, &error)) {
            m_bus->publish(Huayan::Messaging::makeTagSampleMessage(sample));
        } else {
            publishDiagnostic(error);
        }
        return;
    }
    case HyMqttTopicClass::UnsupportedEncoding:
        // Sparkplug B 等二进制编码：明确拒绝，不得按 JSON 解析。
        publishDiagnostic("不支持的编码/协议: Sparkplug B（spBv1.0/）为 protobuf 二进制载荷，"
                          "Huayan 当前不支持，已丢弃: "
                          + topic);
        return;
    case HyMqttTopicClass::Unknown:
        publishDiagnostic("收到未知命名空间报文，已丢弃: " + topic);
        return;
    }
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
    // kind 使用 "protocol"，使投影层可以按“非会话来源”过滤。
    Huayan::Messaging::HyRuntimeSourceStatus status;
    status.source = protocolDiagnosticSource();
    status.kind = "protocol";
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
    if (m_handle == nullptr) {
        return;
    }

    for (const std::string& filter : m_config.subscriptions) {
        std::string error;
        if (!subscribe(filter, &error)) {
            publishDiagnostic(error);
        }
    }
}

void HyPahoMqttAdapter::destroyHandle()
{
    if (m_handle == nullptr) {
        return;
    }
    auto handle = static_cast<MQTTAsync>(m_handle);
    MQTTAsync_destroy(&handle);
    m_handle = nullptr;
}

} // namespace Huayan::Adapters::Mqtt
