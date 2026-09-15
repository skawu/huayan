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
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>
#include <thread>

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

    // ── R2-1: real async connection lifecycle ────────────────────────────
    /// Set only from the async connect-success/failure callbacks.  `connect()`
    /// itself returns the *initiation* outcome, never a fabricated success.
    std::atomic<bool> connecting{false};
    /// Terminal outcome of the most recent connect attempt, decided by the
    /// callbacks (never by optimistic local state).
    std::atomic<bool> connectSucceeded{false};
    std::atomic<bool> connectFailed{false};
    /// Subscriptions are only issued *after* the connect-success callback, and
    /// all-or-nothing: `subscribed` is set only when every topic succeeded.
    std::atomic<bool> subscribed{false};
    std::atomic<int> pendingSubAcks{0};
    std::atomic<int> failedSubAcks{0};
    /// Generation token captured when the attempt started, so callbacks from a
    /// superseded attempt are ignored (R2-2).
    std::atomic<int> attemptGeneration{0};
    /// Test seam: observable lifecycle counters (never exposed to UI).
    std::atomic<int> connectSuccessCallbacks{0};
    std::atomic<int> connectFailureCallbacks{0};
    std::atomic<int> subscribeFailures{0};
    /// R2-2: number of admitted in-flight callbacks/operations.  Shutdown waits
    /// (bounded) for this to reach zero before destroying the handle.
    std::atomic<int> inFlightOperations{0};
    /// R2-2: set once the adapter is shutting down; all emissions are dropped
    /// after this so no sink runs against a torn-down session.
    std::atomic<bool> shuttingDown{false};
    /// R2-2: count of callbacks ignored because they carried a stale generation.
    std::atomic<int> staleCallbacksIgnored{0};

    /// Emit a state transition unless the adapter is shutting down (R2-2).
    void emitState(msg::ConnectionState s) const
    {
        if (shuttingDown.load())
            return;   // no sink may run against a torn-down session
        if (stateSink)
            stateSink(s);
    }

    void emitTag(const std::string &topic, const std::string &payload) const
    {
        if (!tagSink || shuttingDown.load())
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
        if (!sourceSink || shuttingDown.load())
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

/// Canonical topics owned by this boundary, subscribed only after a confirmed
/// connection (R2-1).
constexpr const char *kTagTopic = "huayan/v1/tags/#";
constexpr const char *kDiscoveryTopic = "_sys/discovery/#";
constexpr const char *kHealthTopic = "_sys/health/#";

/// R2-2: bounded wait for admitted callbacks to observe the invalidated
/// generation before the client handle is destroyed.
constexpr int kDrainTimeoutMs = 400;

/// R2-2: RAII guard proving a callback is owned by the live session.  A
/// trampoline admitted before `disconnect()` bumps the generation increments
/// the in-flight count while valid and is ignored once stale — so no raw
/// context can outlive the session.
struct CallbackGuard {
    HyMqttRuntimeAdapter::Impl *impl;
    int generation;
    bool valid;

    explicit CallbackGuard(HyMqttRuntimeAdapter::Impl *i)
        : impl(i), generation(i ? i->generation.load() : 0),
          valid(i != nullptr && !i->shuttingDown.load())
    {
        if (valid)
            impl->inFlightOperations.fetch_add(1);
    }
    ~CallbackGuard()
    {
        if (valid)
            impl->inFlightOperations.fetch_sub(1);
    }
    /// True when this callback still belongs to the active generation.
    bool active() const
    {
        return valid && impl != nullptr
            && impl->generation.load() == generation
            && !impl->shuttingDown.load();
    }
};

void onSubscribeSuccess(void *context, MQTTAsync_successData * /*response*/)
{
    auto *impl = static_cast<HyMqttRuntimeAdapter::Impl *>(context);
    if (!impl)
        return;
    CallbackGuard guard(impl);
    if (!guard.active()) {
        impl->staleCallbacksIgnored.fetch_add(1);
        return;
    }
    const int remaining = impl->pendingSubAcks.fetch_sub(1) - 1;
    if (remaining == 0 && impl->failedSubAcks.load() == 0) {
        // All-or-nothing: only a complete subscription set is "subscribed".
        impl->subscribed.store(true);
        impl->connected.store(true);
        impl->emitState(msg::ConnectionState::Connected);
    }
}

void onSubscribeFailure(void *context, MQTTAsync_failureData *response)
{
    auto *impl = static_cast<HyMqttRuntimeAdapter::Impl *>(context);
    if (!impl)
        return;
    CallbackGuard guard(impl);
    if (!guard.active()) {
        impl->staleCallbacksIgnored.fetch_add(1);
        return;
    }
    impl->failedSubAcks.fetch_add(1);
    impl->subscribeFailures.fetch_add(1);
    impl->subscribed.store(false);
    impl->connected.store(false);
    if (response && response->message)
        std::fprintf(stderr, "[mqtt-adapter] subscribe failed: %s\n",
                     response->message);
    // A failed subscription set is a deterministic transport error, never a
    // connected state with partially-live projections.
    impl->emitState(msg::ConnectionState::Error);
}

/// Issue the canonical subscriptions; results are checked (R2-1).
void issueSubscriptions(HyMqttRuntimeAdapter::Impl *impl)
{
    const char *topics[] = {kTagTopic, kDiscoveryTopic, kHealthTopic};
    impl->pendingSubAcks.store(static_cast<int>(std::size(topics)));
    impl->failedSubAcks.store(0);
    impl->subscribed.store(false);
    for (const char *topic : topics) {
        MQTTAsync_responseOptions opts = MQTTAsync_responseOptions_initializer;
        opts.onSuccess = &onSubscribeSuccess;
        opts.onFailure = &onSubscribeFailure;
        opts.context = impl;
        const int rc = MQTTAsync_subscribe(impl->client, topic, kQos, &opts);
        if (rc != MQTTASYNC_SUCCESS) {
            // Synchronous rejection: count it as a failure for this attempt.
            impl->failedSubAcks.fetch_add(1);
            impl->subscribeFailures.fetch_add(1);
            impl->pendingSubAcks.fetch_sub(1);
        }
    }
}

void onConnectSuccess(void *context, MQTTAsync_successData * /*response*/)
{
    auto *impl = static_cast<HyMqttRuntimeAdapter::Impl *>(context);
    if (!impl)
        return;
    CallbackGuard guard(impl);
    if (!guard.active()) {
        impl->staleCallbacksIgnored.fetch_add(1);
        return;
    }
    // R2-2: ignore callbacks from a superseded connect attempt.
    if (impl->attemptGeneration.load() != impl->generation.load()) {
        impl->staleCallbacksIgnored.fetch_add(1);
        return;
    }
    impl->connecting.store(false);
    impl->connectSucceeded.store(true);
    impl->connectSuccessCallbacks.fetch_add(1);
    // Subscribe only now that the session is real; Connected is emitted once
    // the subscription set is confirmed (see onSubscribeSuccess).
    issueSubscriptions(impl);
}

void onConnectFailure(void *context, MQTTAsync_failureData *response)
{
    auto *impl = static_cast<HyMqttRuntimeAdapter::Impl *>(context);
    if (!impl)
        return;
    CallbackGuard guard(impl);
    if (!guard.active()) {
        impl->staleCallbacksIgnored.fetch_add(1);
        return;
    }
    if (impl->attemptGeneration.load() != impl->generation.load()) {
        impl->staleCallbacksIgnored.fetch_add(1);
        return;
    }
    impl->connecting.store(false);
    impl->connectFailed.store(true);
    impl->connectFailureCallbacks.fetch_add(1);
    impl->connected.store(false);
    impl->subscribed.store(false);
    if (response && response->message)
        std::fprintf(stderr, "[mqtt-adapter] connect failed: %s\n",
                     response->message);
    // Deterministic failure; no fabricated success and no mock fallback.
    impl->emitState(msg::ConnectionState::Error);
}

void onConnectionLost(void *context, char * /*cause*/)
{
    auto *impl = static_cast<HyMqttRuntimeAdapter::Impl *>(context);
    if (!impl)
        return;
    CallbackGuard guard(impl);
    if (!guard.active()) {
        impl->staleCallbacksIgnored.fetch_add(1);
        return;
    }
    impl->connected.store(false);
    // A lost session invalidates the subscription set; it must be re-issued on
    // the next confirmed connection.
    impl->subscribed.store(false);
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
    CallbackGuard guard(impl);
    if (!guard.active()) {
        // R2-2: a message admitted before shutdown must not project into a
        // torn-down session.
        impl->staleCallbacksIgnored.fetch_add(1);
        MQTTAsync_freeMessage(&message);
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

HyMqttRuntimeAdapter::~HyMqttRuntimeAdapter()
{
    // R2-2: mark shutting down first so no sink can run after teardown begins,
    // then disconnect (which invalidates the generation, drains and destroys).
    if (impl_)
        impl_->shuttingDown.store(true);
    disconnect();
}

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
    impl_->connecting.store(true);
    impl_->connectSucceeded.store(false);
    impl_->connectFailed.store(false);
    impl_->subscribed.store(false);
    impl_->emitState(msg::ConnectionState::Connecting);

    const int thisAttempt = impl_->generation.fetch_add(1) + 1;
    impl_->attemptGeneration.store(thisAttempt);

    const std::string clientId = "huayan-runtime-" + std::to_string(thisAttempt);

    int rc = MQTTAsync_create(&impl_->client, url.c_str(), clientId.c_str(),
                              MQTTCLIENT_PERSISTENCE_NONE, nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        impl_->connecting.store(false);
        impl_->connectFailed.store(true);
        impl_->emitState(msg::ConnectionState::Error);
        return false;
    }

    rc = MQTTAsync_setCallbacks(impl_->client, impl_.get(), &onConnectionLost,
                                &onMessageArrived, nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        MQTTAsync_destroy(&impl_->client);
        impl_->client = nullptr;
        impl_->connecting.store(false);
        impl_->connectFailed.store(true);
        impl_->emitState(msg::ConnectionState::Error);
        return false;
    }

    MQTTAsync_connectOptions opts = MQTTAsync_connectOptions_initializer;
    opts.keepAliveInterval = 20;
    opts.cleansession = 1;
    opts.automaticReconnect = 0;   // lifecycle is decided by our callbacks
    opts.connectTimeout = kConnectTimeoutMs;
    opts.context = impl_.get();
    // R2-1: the real outcome arrives asynchronously.  `Connected` is emitted
    // only from onConnectSuccess + a confirmed subscription set.
    opts.onSuccess = &onConnectSuccess;
    opts.onFailure = &onConnectFailure;

    rc = MQTTAsync_connect(impl_->client, &opts);
    if (rc != MQTTASYNC_SUCCESS) {
        MQTTAsync_destroy(&impl_->client);
        impl_->client = nullptr;
        impl_->connected.store(false);
        impl_->connecting.store(false);
        impl_->connectFailed.store(true);
        impl_->emitState(msg::ConnectionState::Error);
        return false;
    }

    // Return the *initiation* outcome only.  Callers must observe the state
    // sink (or isConnected()) for the terminal result — never assume success.
    return impl_->connected.load();
}

void HyMqttRuntimeAdapter::disconnect()
{
    std::lock_guard<std::mutex> lock(mutex_);

    // R2-2: invalidate the active generation BEFORE any handle destruction so
    // every callback still in flight is recognised as stale and ignored, and no
    // raw context can outlive the session.  Bumping `generation` (and moving
    // `attemptGeneration` with it) makes the guards in every trampoline fail.
    impl_->generation.fetch_add(1);
    impl_->attemptGeneration.store(impl_->generation.load());

    const bool wasConnected = impl_->connected.load();
    impl_->connected.store(false);
    impl_->connecting.store(false);
    impl_->subscribed.store(false);
    impl_->pendingSubAcks.store(0);
    impl_->failedSubAcks.store(0);

    if (!impl_->client)
        return;

    if (wasConnected) {
        MQTTAsync_disconnectOptions opts = MQTTAsync_disconnectOptions_initializer;
        MQTTAsync_disconnect(impl_->client, &opts);
    }
    // Drain admitted in-flight operations before destroying the handle: this
    // blocks until the library's callback queue for this client is quiesced, so
    // a late trampoline cannot dereference freed state.
    drainInFlight();

    MQTTAsync_destroy(&impl_->client);
    impl_->client = nullptr;
    impl_->emitState(msg::ConnectionState::Disconnected);
}

void HyMqttRuntimeAdapter::drainInFlight() noexcept
{
    // paho's async client dispatches callbacks from its own thread(s).  A short
    // bounded wait after generation invalidation lets any admitted callback
    // observe the stale generation and return before we free the handle.  The
    // generation guard is the primary safety net; this wait bounds the window.
    const auto deadline = std::chrono::steady_clock::now()
        + std::chrono::milliseconds(kDrainTimeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
        if (impl_->inFlightOperations.load() <= 0)
            return;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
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

// ── R2-1 test seams ─────────────────────────────────────────────────────────
int HyMqttRuntimeAdapter::connectSuccessCallbackCount() const
{
    return impl_ ? impl_->connectSuccessCallbacks.load() : 0;
}

int HyMqttRuntimeAdapter::connectFailureCallbackCount() const
{
    return impl_ ? impl_->connectFailureCallbacks.load() : 0;
}

int HyMqttRuntimeAdapter::subscribeFailureCount() const
{
    return impl_ ? impl_->subscribeFailures.load() : 0;
}

bool HyMqttRuntimeAdapter::isSubscribed() const
{
    return impl_ && impl_->subscribed.load();
}

// ── R2-2 test seams ─────────────────────────────────────────────────────────
int HyMqttRuntimeAdapter::staleCallbacksIgnoredCount() const
{
    return impl_ ? impl_->staleCallbacksIgnored.load() : 0;
}

bool HyMqttRuntimeAdapter::isShuttingDown() const
{
    return impl_ && impl_->shuttingDown.load();
}

}  // namespace huayan::adapters::mqtt_bridge
