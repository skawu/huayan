/// Huayan — MQTT runtime adapter implementation (paho.mqtt.c C API).
///
/// #1187: owns the broker session; projects tag/source updates to the Runtime
/// port and accepts publish commands.  No Qt, no paho.mqtt.cpp.

#include "HyMqttRuntimeAdapter.h"

#ifndef HUAYAN_MQTT_ADAPTER
#  define HUAYAN_MQTT_ADAPTER 0
#endif

#if HUAYAN_MQTT_ADAPTER
#  include <MQTTAsync.h>
#endif

#include <atomic>
#include <chrono>
#include <cstring>
#include <string>

namespace huayan::adapters::mqtt_bridge {

namespace {

namespace msg = huayan::runtime::messaging;

constexpr int kQos = 1;
constexpr int kConnectTimeoutMs = 4000;

/// Parse "tcp://host:port" into the paho server URI (kept as-is for paho,
/// which accepts the same scheme) and an optional client identity.
std::string normalizeBrokerUrl(const std::string &brokerUrl)
{
    if (brokerUrl.empty())
        return std::string();
    return brokerUrl;
}

/// Extract the tag path from a `huayan/v1/tags/<path>` topic, or empty when the
/// topic is not a tag topic.
std::string tagPathFromTopic(const std::string &topic)
{
    static const std::string prefix = "huayan/v1/tags/";
    if (topic.rfind(prefix, 0) != 0)
        return std::string();
    return topic.substr(prefix.size());
}

std::string sourceNameFromTopic(const std::string &topic)
{
    static const std::string prefix = "_sys/discovery/";
    static const std::string health = "_sys/health/";
    if (topic.rfind(prefix, 0) == 0)
        return topic.substr(prefix.size());
    if (topic.rfind(health, 0) == 0)
        return topic.substr(health.size());
    return std::string();
}

}  // namespace

struct HyMqttRuntimeAdapter::Impl {
    MQTTAsync client{nullptr};
    IRuntimeMessagingPort::TagSink tagSink;
    IRuntimeMessagingPort::SourceSink sourceSink;
    IRuntimeMessagingPort::StateSink stateSink;
    IRuntimeMessagingPort::ActionOutcomeSink actionOutcomeSink;
    std::atomic<bool> connected{false};
    std::atomic<int> generation{0};
    /// Explicit dev/test mock selection.  Default false: mock is NEVER inferred
    /// from a missing transport or an unavailable broker (#1187 req. 3).
    std::atomic<bool> mockSelected{false};
    std::string brokerUrl;

    void emitState(msg::ConnectionState s) const
    {
        if (stateSink)
            stateSink(s);
    }

    void emitTag(const std::string &topic, const std::string &payload) const
    {
        if (!tagSink)
            return;
        const std::string tagPath = tagPathFromTopic(topic);
        if (tagPath.empty())
            return;
        msg::TagUpdate update;
        update.tagPath = tagPath;
        update.value = std::strtod(payload.c_str(), nullptr);
        update.quality = 0;  // Good: payload parsed by the adapter boundary
        update.timestamp = static_cast<std::int64_t>(
            std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count());
        tagSink(update);
    }

    void emitSource(const std::string &topic) const
    {
        if (!sourceSink)
            return;
        const std::string name = sourceNameFromTopic(topic);
        if (name.empty())
            return;
        msg::SourceUpdate update;
        update.name = name;
        update.type = "mqtt";
        update.state = msg::ConnectionState::Connected;
        sourceSink(update);
    }
};

namespace {

void onConnectionLost(void *context, char * /*cause*/)
{
    auto *impl = static_cast<HyMqttRuntimeAdapter::Impl *>(context);
    if (!impl)
        return;
    impl->connected.store(false);
    impl->emitState(msg::ConnectionState::Disconnected);
}

int onMessageArrived(void *context, char *topicName, int /*topicLen*/,
                     MQTTAsync_message *message)
{
    auto *impl = static_cast<HyMqttRuntimeAdapter::Impl *>(context);
    if (!impl || !topicName || !message) {
        if (message)
            MQTTAsync_freeMessage(&message);
        if (topicName)
            MQTTAsync_free(topicName);
        return 1;
    }
    const std::string topic(topicName);
    const std::string payload(static_cast<const char *>(message->payload),
                              static_cast<std::size_t>(message->payloadlen));
    impl->emitTag(topic, payload);
    impl->emitSource(topic);
    MQTTAsync_freeMessage(&message);
    MQTTAsync_free(topicName);
    return 1;
}

}  // namespace

HyMqttRuntimeAdapter::HyMqttRuntimeAdapter() : impl_(std::make_unique<Impl>()) {}

HyMqttRuntimeAdapter::~HyMqttRuntimeAdapter() { disconnect(); }

// ── IRuntimeMessagingPort ───────────────────────────────────────────────

bool HyMqttRuntimeAdapter::connect(const std::string &brokerUrl)
{
    std::lock_guard<std::mutex> lock(mutex_);

    const std::string url = normalizeBrokerUrl(brokerUrl);
    if (url.empty()) {
        // Fail closed: no broker configured.  Never fabricate data.
        impl_->connected.store(false);
        impl_->emitState(msg::ConnectionState::Error);
        return false;
    }

    impl_->brokerUrl = url;
    impl_->emitState(msg::ConnectionState::Connecting);

    const std::string clientId =
        "huayan-runtime-" + std::to_string(impl_->generation.fetch_add(1) + 1);

    int rc = MQTTAsync_create(&impl_->client, url.c_str(), clientId.c_str(),
                              MQTTCLIENT_PERSISTENCE_NONE, nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        impl_->emitState(msg::ConnectionState::Error);
        return false;
    }

    rc = MQTTAsync_setCallbacks(impl_->client, impl_.get(), &onConnectionLost,
                                &onMessageArrived, nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        MQTTAsync_destroy(&impl_->client);
        impl_->emitState(msg::ConnectionState::Error);
        return false;
    }

    MQTTAsync_connectOptions opts = MQTTAsync_connectOptions_initializer;
    opts.keepAliveInterval = 20;
    opts.cleansession = 1;
    opts.automaticReconnect = 1;
    opts.connectTimeout = kConnectTimeoutMs;
    opts.context = impl_.get();

    rc = MQTTAsync_connect(impl_->client, &opts);
    if (rc != MQTTASYNC_SUCCESS) {
        MQTTAsync_destroy(&impl_->client);
        impl_->client = nullptr;
        impl_->connected.store(false);
        impl_->emitState(msg::ConnectionState::Error);
        return false;
    }

    // Subscribe to the canonical tag + sys topics owned by this boundary.
    MQTTAsync_subscribe(impl_->client, "huayan/v1/tags/#", kQos, nullptr);
    MQTTAsync_subscribe(impl_->client, "_sys/discovery/#", kQos, nullptr);
    MQTTAsync_subscribe(impl_->client, "_sys/health/#", kQos, nullptr);

    impl_->connected.store(true);
    impl_->emitState(msg::ConnectionState::Connected);
    return true;
}

void HyMqttRuntimeAdapter::disconnect()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!impl_ || !impl_->client)
        return;

    if (impl_->connected.load()) {
        MQTTAsync_disconnectOptions opts = MQTTAsync_disconnectOptions_initializer;
        MQTTAsync_disconnect(impl_->client, &opts);
    }
    MQTTAsync_destroy(&impl_->client);
    impl_->client = nullptr;
    impl_->connected.store(false);
    impl_->emitState(msg::ConnectionState::Disconnected);
}

bool HyMqttRuntimeAdapter::isConnected() const
{
    return impl_ && impl_->connected.load();
}

msg::CommandResult HyMqttRuntimeAdapter::publish(
    const msg::PublishCommand &command)
{
    msg::CommandResult result;
    std::lock_guard<std::mutex> lock(mutex_);

    if (!impl_ || !impl_->client || !impl_->connected.load()) {
        result.accepted = false;
        result.detail = "no active MQTT session";
        return result;
    }

    const std::string topic = "huayan/v1/tags/" + command.tagPath;
    const std::string payload = std::to_string(command.value);

    MQTTAsync_message message = MQTTAsync_message_initializer;
    message.payload = const_cast<char *>(payload.c_str());
    message.payloadlen = static_cast<int>(payload.size());
    message.qos = kQos;
    message.retained = 0;

    const int rc = MQTTAsync_sendMessage(impl_->client, topic.c_str(), &message,
                                         nullptr);
    result.accepted = (rc == MQTTASYNC_SUCCESS);
    if (!result.accepted)
        result.detail = MQTTAsync_strerror(rc);
    return result;
}

void HyMqttRuntimeAdapter::setTagSink(TagSink sink)
{
    std::lock_guard<std::mutex> lock(mutex_);
    impl_->tagSink = std::move(sink);
}

void HyMqttRuntimeAdapter::setSourceSink(SourceSink sink)
{
    std::lock_guard<std::mutex> lock(mutex_);
    impl_->sourceSink = std::move(sink);
}

void HyMqttRuntimeAdapter::setStateSink(StateSink sink)
{
    std::lock_guard<std::mutex> lock(mutex_);
    impl_->stateSink = std::move(sink);
}

void HyMqttRuntimeAdapter::setActionOutcomeSink(ActionOutcomeSink sink)
{
    std::lock_guard<std::mutex> lock(mutex_);
    impl_->actionOutcomeSink = std::move(sink);
}

// ── control write-back (#1187) ──────────────────────────────────────────────
//
// The adapter is the transport authority: it builds the action topic, encodes
// the payload and owns acknowledgement.  The Runtime supplies only controlled
// fields.
runtime::messaging::CommandResult HyMqttRuntimeAdapter::submitAction(
    const runtime::messaging::ActionCommand &command,
    runtime::messaging::CommandMode mode)
{
    msg::CommandResult result;

    if (mode == msg::CommandMode::Mock) {
        // Simulated success is legal ONLY here — an explicit mock selection.
        if (!impl_->mockSelected.load()) {
            result.accepted = false;
            result.detail = "mock requested but mock adapter is not selected";
            return result;
        }
        result.accepted = true;
        result.detail = "simulated by explicit mock adapter";
        // Deterministic completion, tagged with the current generation so it
        // passes the same staleness filter as a real result.
        msg::ActionOutcome outcome;
        outcome.actionId = command.actionId;
        outcome.success = true;
        outcome.message = "Simulated: " + command.actionType;
        outcome.generation = impl_->generation.load();
        deliverActionOutcome(outcome);
        return result;
    }

    // Real mode: fail closed when no live session exists.  Never fabricate.
    if (!impl_->connected.load() || impl_->client == nullptr) {
        result.accepted = false;
        result.detail = "no active broker session; action refused";
        return result;
    }

    // Topic construction + payload encoding belong to the adapter boundary.
    const std::string topic = "huayan/v1/action/" + command.area + "/"
        + command.device + "/" + command.tag;
    const std::string &payload = command.payloadJson;

    MQTTAsync_message message = MQTTAsync_message_initializer;
    message.payload = const_cast<char *>(payload.c_str());
    message.payloadlen = static_cast<int>(payload.size());
    message.qos = kQos;
    message.retained = 0;

    const int rc = MQTTAsync_sendMessage(impl_->client, topic.c_str(), &message,
                                         nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        result.accepted = false;
        result.detail = std::string("publish failed: ")
            + MQTTAsync_strerror(rc);
        return result;
    }

    result.accepted = true;
    result.detail = "submitted to broker";
    return result;
}

bool HyMqttRuntimeAdapter::isMockSelected() const
{
    return impl_ && impl_->mockSelected.load();
}

void HyMqttRuntimeAdapter::setMockSelected(bool mock)
{
    if (impl_)
        impl_->mockSelected.store(mock);
}

std::int64_t HyMqttRuntimeAdapter::sessionGeneration() const
{
    return impl_ ? static_cast<std::int64_t>(impl_->generation.load()) : 0;
}

void HyMqttRuntimeAdapter::deliverActionOutcome(
    const runtime::messaging::ActionOutcome &outcome)
{
    ActionOutcomeSink sink;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        sink = impl_->actionOutcomeSink;
    }
    // Stale/old-session results are ignored, so an external or outdated message
    // cannot complete a pending command (#1187 frozen requirement 5).
    if (outcome.generation != sessionGeneration()) {
        return;
    }
    if (sink)
        sink(outcome);
}

int HyMqttRuntimeAdapter::sessionGenerationCount() const
{
    return impl_ ? impl_->generation.load() : 0;
}

}  // namespace huayan::adapters::mqtt_bridge
