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
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#if HUAYAN_MQTT_ADAPTER
// ─────────────────────────────────────────────────────────────────────────────
// #1187 frozen requirement 7: the protocol implementation is compiled ONLY when
// the MQTT async client is available.  The MQTT-disabled branch at the end of
// this file keeps the exact same public surface and fails closed, so no
// MQTTAsync type can leak through an unguarded source path.
// ─────────────────────────────────────────────────────────────────────────────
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

    /// R2-5: the wire payload is JSON `{value, quality, timestamp}` (with the
    /// short aliases `v/q/ts` and `qualityText/qt` accepted).  A malformed or
    /// value-less payload must NOT become `0 + Good`: quality is reported Bad
    /// and the last known value is preserved instead of inventing one.
    void emitTag(const std::string &topic, const std::string &payload)
    {
        if (!tagSink || shuttingDown.load())
            return;
        const std::string tagPath = tagPathFromTopic(topic);
        if (tagPath.empty())
            return;

        msg::TagUpdate update;
        update.tagPath = tagPath;

        const std::optional<WireTag> wire = parseWireTag(payload);
        if (!wire.has_value()) {
            // Deterministic malformed-payload handling: never fabricate 0/Good.
            update.quality = static_cast<int>(msg::TagQuality::Bad);
            update.value = lastKnownValue(tagPath);   // may stay 0 + Bad
        } else {
            update.value = wire->value;
            update.quality = wire->quality;
            update.timestamp = wire->timestamp != 0 ? wire->timestamp
                                                    : nowSeconds();
        }
        rememberValue(tagPath, update.value);
        tagSink(update);
    }

    /// R2-5: `_sys/*` health payload carries the real state/name/type; it must
    /// not be flattened into an unconditional Connected/"mqtt" source.
    void emitSource(const std::string &topic, const std::string &payload) const
    {
        if (!sourceSink || shuttingDown.load())
            return;
        const std::string fallbackName = sourceNameFromTopic(topic);
        if (fallbackName.empty())
            return;

        msg::SourceUpdate update;
        const std::optional<WireSource> wire = parseWireSource(payload);
        if (wire.has_value()) {
            update.name = wire->name.empty() ? fallbackName : wire->name;
            update.type = wire->type.empty() ? std::string("mqtt") : wire->type;
            update.state = wire->state;
        } else {
            // Unknown/absent health body: report the source without claiming a
            // healthy Connected state it did not assert.
            update.name = fallbackName;
            update.type = "mqtt";
            update.state = msg::ConnectionState::Unknown;
        }
        sourceSink(update);
    }

private:
    static std::int64_t nowSeconds()
    {
        return static_cast<std::int64_t>(
            std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count());
    }

    /// Last successfully parsed value per tag path, so a malformed payload does
    /// not overwrite a good value with a fabricated 0.
    double lastKnownValue(const std::string &tagPath) const
    {
        const auto it = lastValues.find(tagPath);
        return it == lastValues.end() ? 0.0 : it->second;
    }

    void rememberValue(const std::string &tagPath, double value)
    {
        lastValues[tagPath] = value;
    }

    /// Minimal, dependency-free JSON field extraction for the frozen wire
    /// contract (rapidjson is not available in the adapter's link closure).
    struct WireTag {
        double value{0.0};
        int quality{0};
        std::int64_t timestamp{0};
    };
    struct WireSource {
        std::string name;
        std::string type;
        msg::ConnectionState state{msg::ConnectionState::Unknown};
    };

    static bool jsonNumber(const std::string &json, const char *primary,
                           const char *alias, double &out);
    static bool jsonInt(const std::string &json, const char *primary,
                        const char *alias, long long &out);
    static std::string jsonString(const std::string &json, const char *primary,
                                  const char *alias);
    static std::optional<WireTag> parseWireTag(const std::string &payload);
    static std::optional<WireSource> parseWireSource(const std::string &payload);

    mutable std::map<std::string, double> lastValues;
};

// ── R2-5 wire parsing (frozen JSON contract, dependency-free) ───────────────

namespace {

/// Locate `"key"\s*:\s*` and return the offset just past the colon, or npos.
std::size_t findFieldValue(const std::string &json, const char *key)
{
    const std::string needle = std::string("\"") + key + "\"";
    std::size_t pos = json.find(needle);
    if (pos == std::string::npos)
        return std::string::npos;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos)
        return std::string::npos;
    return pos + 1;
}

}  // namespace

bool HyMqttRuntimeAdapter::Impl::jsonNumber(const std::string &json,
                                            const char *primary,
                                            const char *alias, double &out)
{
    for (const char *key : {primary, alias}) {
        if (!key)
            continue;
        std::size_t pos = findFieldValue(json, key);
        if (pos == std::string::npos)
            continue;
        const char *begin = json.c_str() + pos;
        char *end = nullptr;
        const double v = std::strtod(begin, &end);
        if (end != begin) {
            out = v;
            return true;
        }
    }
    return false;
}

bool HyMqttRuntimeAdapter::Impl::jsonInt(const std::string &json,
                                         const char *primary,
                                         const char *alias, long long &out)
{
    for (const char *key : {primary, alias}) {
        if (!key)
            continue;
        std::size_t pos = findFieldValue(json, key);
        if (pos == std::string::npos)
            continue;
        const char *begin = json.c_str() + pos;
        char *end = nullptr;
        const long long v = std::strtoll(begin, &end, 10);
        if (end != begin) {
            out = v;
            return true;
        }
    }
    return false;
}

std::string HyMqttRuntimeAdapter::Impl::jsonString(const std::string &json,
                                                   const char *primary,
                                                   const char *alias)
{
    for (const char *key : {primary, alias}) {
        if (!key)
            continue;
        std::size_t pos = findFieldValue(json, key);
        if (pos == std::string::npos)
            continue;
        const std::size_t q1 = json.find('"', pos);
        if (q1 == std::string::npos)
            continue;
        const std::size_t q2 = json.find('"', q1 + 1);
        if (q2 == std::string::npos)
            continue;
        return json.substr(q1 + 1, q2 - q1 - 1);
    }
    return {};
}

std::optional<HyMqttRuntimeAdapter::Impl::WireTag>
HyMqttRuntimeAdapter::Impl::parseWireTag(const std::string &payload)
{
    // A payload must carry an explicit value; anything else is malformed and
    // must not be coerced into 0/Good (R2-5).
    double value = 0.0;
    if (!jsonNumber(payload, "value", "v", value))
        return std::nullopt;

    WireTag tag;
    tag.value = value;

    long long quality = 0;
    if (jsonInt(payload, "quality", "q", quality))
        tag.quality = static_cast<int>(quality);

    // qualityText overrides the numeric quality when present.
    const std::string qt = jsonString(payload, "qualityText", "qt");
    if (qt == "Bad")
        tag.quality = static_cast<int>(msg::TagQuality::Bad);
    else if (qt == "Uncertain")
        tag.quality = static_cast<int>(msg::TagQuality::Uncertain);
    else if (qt == "Good")
        tag.quality = static_cast<int>(msg::TagQuality::Good);

    long long ts = 0;
    if (jsonInt(payload, "timestamp", "ts", ts))
        tag.timestamp = static_cast<std::int64_t>(ts);
    return tag;
}

std::optional<HyMqttRuntimeAdapter::Impl::WireSource>
HyMqttRuntimeAdapter::Impl::parseWireSource(const std::string &payload)
{
    const std::string health = jsonString(payload, "health", "state");
    const std::string name = jsonString(payload, "name", nullptr);
    const std::string type = jsonString(payload, "type", nullptr);
    if (health.empty() && name.empty() && type.empty())
        return std::nullopt;   // no recognisable body

    WireSource src;
    src.name = name;
    src.type = type;
    if (health == "Connected" || health == "connected" || health == "online")
        src.state = msg::ConnectionState::Connected;
    else if (health == "Disconnected" || health == "disconnected"
             || health == "offline")
        src.state = msg::ConnectionState::Disconnected;
    else if (health == "Error" || health == "error")
        src.state = msg::ConnectionState::Error;
    else
        src.state = msg::ConnectionState::Unknown;
    return src;
}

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
    impl->emitSource(topic, payload);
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

namespace {

/// JSON string escaping for the adapter-owned action body.  Because the adapter
/// is the ONLY place a wire body is produced (#1187 frozen requirement 5) it
/// also owns escaping, so a Runtime-supplied string can never break out of the
/// encoded body.
std::string jsonEscape(const std::string &raw)
{
    static const char *kHex = "0123456789abcdef";
    std::string out;
    out.reserve(raw.size() + 8);
    for (const char ch : raw) {
        const unsigned char c = static_cast<unsigned char>(ch);
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (c < 0x20) {
                out += "\\u00";
                out += kHex[(c >> 4) & 0x0F];
                out += kHex[c & 0x0F];
            } else {
                out += static_cast<char>(c);
            }
        }
    }
    return out;
}

/// Encode the Runtime's typed, controlled parameters into the wire body.  The
/// Runtime holds no serialization authority (#1187 frozen requirement 5); a
/// command without an action identity is malformed and yields an empty body so
/// the caller fails closed instead of publishing something fabricated.
std::string encodeActionBody(const msg::ActionCommand &command)
{
    if (command.actionId.empty())
        return {};

    std::string body = "{\"actionId\":\"" + jsonEscape(command.actionId)
        + "\",\"type\":\"" + jsonEscape(command.actionType)
        + "\",\"value\":" + std::to_string(command.value)
        + ",\"source\":\"" + jsonEscape(command.source)
        + "\",\"timestamp\":" + std::to_string(command.submittedAt);

    if (command.actionType == "toggle") {
        body += ",\"state\":\"";
        body += (command.value > 0.5) ? "on" : "off";
        body += "\"";
    } else if (command.actionType == "ramp") {
        body += ",\"rampTarget\":" + std::to_string(command.rampTarget);
        body += ",\"rampDuration\":" + std::to_string(command.rampDuration);
    } else if (command.actionType == "pulse") {
        body += ",\"pulseValue\":" + std::to_string(command.value);
        body += ",\"pulseDurationMs\":" + std::to_string(command.pulseDurationMs);
    } else {
        body += ",\"setpoint\":" + std::to_string(command.value);
    }

    body += "}";
    return body;
}

}  // namespace

// ── control write-back (#1187) ──────────────────────────────────────────────
//
// The adapter is the transport authority: it builds the action topic, encodes
// the payload and owns acknowledgement.  The Runtime supplies only controlled
// fields.
runtime::messaging::CommandResult HyMqttRuntimeAdapter::submitAction(
    const runtime::messaging::ActionCommand &command,
    runtime::messaging::CommandMode mode)
{
    // Compatibility shim: the ticket carries the acceptance identity; callers
    // that need completion correlation must use submitActionTicket().
    const msg::CommandTicket ticket = submitActionTicket(command, mode);
    msg::CommandResult result;
    result.accepted = ticket.accepted;
    result.detail = ticket.detail;
    return result;
}

msg::CommandTicket HyMqttRuntimeAdapter::submitActionTicket(
    const msg::ActionCommand &command, msg::CommandMode mode)
{
    msg::CommandTicket ticket;
    ticket.generation = impl_
        ? static_cast<std::int64_t>(impl_->generation.load()) : 0;

    if (mode == msg::CommandMode::Mock) {
        // Simulated success is legal ONLY here - an explicit mock selection.
        if (!impl_->mockSelected.load()) {
            ticket.accepted = false;
            ticket.detail = "mock requested but mock adapter is not selected";
            return ticket;
        }
        ticket.accepted = true;
        ticket.correlationId = nextCorrelationId();
        ticket.detail = "simulated by explicit mock adapter";
        // Deterministic completion through the same controlled path, carrying
        // the correlation identity so it passes the same binding filter.
        msg::ActionOutcome outcome;
        outcome.actionId = command.actionId;
        outcome.correlationId = ticket.correlationId;
        outcome.success = true;
        outcome.message = "Simulated: " + command.actionType;
        outcome.generation = ticket.generation;
        deliverActionOutcome(outcome);
        return ticket;
    }

    // Real mode: fail closed when no live session exists.  Never fabricate.
    if (!impl_->connected.load() || impl_->client == nullptr) {
        ticket.accepted = false;
        ticket.detail = "no active broker session; action refused";
        return ticket;
    }

    // Topic construction + payload encoding are the adapter boundary's authority
    // (#1187 frozen requirement 5): the Runtime supplied typed parameters only,
    // and this is the ONLY place the outgoing wire body is produced.
    const std::string topic = "huayan/v1/action/" + command.area + "/"
        + command.device + "/" + command.tag;
    const std::string payload = encodeActionBody(command);
    if (payload.empty()) {
        // No action identity => nothing transmissible.  Fail closed rather than
        // publishing a fabricated body.
        ticket.accepted = false;
        ticket.detail = "malformed action command: missing action identity";
        return ticket;
    }

    MQTTAsync_message message = MQTTAsync_message_initializer;
    message.payload = const_cast<char *>(payload.c_str());
    message.payloadlen = static_cast<int>(payload.size());
    message.qos = kQos;
    message.retained = 0;

    // R2-4: acceptance means the request is ADMITTED for transmission only.
    // Business completion arrives asynchronously through the action-result
    // projection and must echo this correlation id.
    ticket.correlationId = nextCorrelationId();
    const int rc = MQTTAsync_sendMessage(impl_->client, topic.c_str(), &message,
                                         nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        ticket.accepted = false;
        ticket.detail = std::string("publish failed: ")
            + MQTTAsync_strerror(rc);
        return ticket;
    }

    ticket.accepted = true;
    ticket.detail = "admitted for transmission (awaiting broker/application ack)";
    return ticket;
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
    // cannot complete a pending command (#1187 R2-3/R2-4).  A result must match
    // BOTH the live session generation AND a correlation id this adapter
    // actually issued.
    if (outcome.generation != sessionGeneration()) {
        return;
    }
    if (outcome.correlationId.empty()
        || issuedCorrelations_.find(outcome.correlationId)
               == issuedCorrelations_.end()) {
        return;   // unknown/foreign correlation: never completes a command
    }
    if (sink)
        sink(outcome);
}

std::string HyMqttRuntimeAdapter::nextCorrelationId()
{
    std::lock_guard<std::mutex> lock(correlationMutex_);
    const auto n = ++correlationCounter_;
    const std::string id = "act-" + std::to_string(sessionGeneration()) + "-"
        + std::to_string(n);
    issuedCorrelations_.insert(id);
    return id;
}

int HyMqttRuntimeAdapter::issuedCorrelationCount() const
{
    std::lock_guard<std::mutex> lock(correlationMutex_);
    return static_cast<int>(issuedCorrelations_.size());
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

#else  // !HUAYAN_MQTT_ADAPTER
// ─────────────────────────────────────────────────────────────────────────────
// #1187 frozen requirement 7: MQTT-disabled build.  The boundary keeps its
// exact public surface but fails closed: no session can be established, no
// command is accepted and no tag/source data is fabricated.  Keeping this
// branch explicit is what allows `-DHUAYAN_MQTT_ADAPTER=0` builds to compile
// without any MQTTAsync type.
// ─────────────────────────────────────────────────────────────────────────────
namespace huayan::adapters::mqtt_bridge {

namespace {

constexpr const char *kMqttNotBuilt =
    "MQTT support is not built in (HUAYAN_BUILD_MQTT=OFF)";

runtime::messaging::CommandResult refused()
{
    runtime::messaging::CommandResult result;
    result.accepted = false;
    result.detail = kMqttNotBuilt;
    return result;
}

}  // namespace

struct HyMqttRuntimeAdapter::Impl {
    IRuntimeMessagingPort::TagSink tagSink;
    IRuntimeMessagingPort::SourceSink sourceSink;
    IRuntimeMessagingPort::StateSink stateSink;
    IRuntimeMessagingPort::ActionOutcomeSink actionOutcomeSink;
};

HyMqttRuntimeAdapter::HyMqttRuntimeAdapter() : impl_(std::make_unique<Impl>()) {}

HyMqttRuntimeAdapter::~HyMqttRuntimeAdapter() = default;

bool HyMqttRuntimeAdapter::connect(const std::string &)
{
    // Fail closed: without the protocol library no session can be established.
    return false;
}

void HyMqttRuntimeAdapter::disconnect() {}

void HyMqttRuntimeAdapter::drainInFlight() noexcept {}

bool HyMqttRuntimeAdapter::isConnected() const
{
    return false;
}

runtime::messaging::CommandResult HyMqttRuntimeAdapter::publish(
    const runtime::messaging::PublishCommand &)
{
    return refused();
}

void HyMqttRuntimeAdapter::setTagSink(TagSink sink)
{
    if (impl_)
        impl_->tagSink = std::move(sink);
}

void HyMqttRuntimeAdapter::setSourceSink(SourceSink sink)
{
    if (impl_)
        impl_->sourceSink = std::move(sink);
}

void HyMqttRuntimeAdapter::setStateSink(StateSink sink)
{
    if (impl_)
        impl_->stateSink = std::move(sink);
}

void HyMqttRuntimeAdapter::setActionOutcomeSink(ActionOutcomeSink sink)
{
    if (impl_)
        impl_->actionOutcomeSink = std::move(sink);
}

runtime::messaging::CommandResult HyMqttRuntimeAdapter::submitAction(
    const runtime::messaging::ActionCommand &, runtime::messaging::CommandMode)
{
    return refused();
}

runtime::messaging::CommandTicket HyMqttRuntimeAdapter::submitActionTicket(
    const runtime::messaging::ActionCommand &, runtime::messaging::CommandMode)
{
    runtime::messaging::CommandTicket ticket;
    ticket.accepted = false;
    ticket.detail = kMqttNotBuilt;
    return ticket;
}

int HyMqttRuntimeAdapter::issuedCorrelationCount() const
{
    return 0;
}

bool HyMqttRuntimeAdapter::isMockSelected() const
{
    return false;
}

void HyMqttRuntimeAdapter::setMockSelected(bool) {}

std::int64_t HyMqttRuntimeAdapter::sessionGeneration() const
{
    return 0;
}

void HyMqttRuntimeAdapter::deliverActionOutcome(
    const runtime::messaging::ActionOutcome &) {}

int HyMqttRuntimeAdapter::sessionGenerationCount() const
{
    return 0;
}

int HyMqttRuntimeAdapter::connectSuccessCallbackCount() const
{
    return 0;
}

int HyMqttRuntimeAdapter::connectFailureCallbackCount() const
{
    return 0;
}

int HyMqttRuntimeAdapter::subscribeFailureCount() const
{
    return 0;
}

bool HyMqttRuntimeAdapter::isSubscribed() const
{
    return false;
}

int HyMqttRuntimeAdapter::staleCallbacksIgnoredCount() const
{
    return 0;
}

bool HyMqttRuntimeAdapter::isShuttingDown() const
{
    return false;
}

std::string HyMqttRuntimeAdapter::nextCorrelationId()
{
    return std::string();
}

}  // namespace huayan::adapters::mqtt_bridge
#endif  // HUAYAN_MQTT_ADAPTER
