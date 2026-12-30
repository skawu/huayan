/// Huayan — MQTT runtime adapter implementation (paho.mqtt.c C API).
///
/// #1187: owns the broker session; projects tag/source updates to the Runtime
/// port and accepts publish commands.  No Qt, no paho.mqtt.cpp.

#include "hy_mqtt_runtime_adapter.h"
#include "huayan/runtime/messaging/MqttEndpointQualification.h"

#ifndef HUAYAN_MQTT_ADAPTER
#  define HUAYAN_MQTT_ADAPTER 0
#endif

#if HUAYAN_MQTT_ADAPTER
#  include <MQTTAsync.h>
#  include <rapidjson/document.h>
#endif

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(_WIN32)
#  include <process.h>
#else
#  include <unistd.h>
#endif
#include <initializer_list>
#include <iterator>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

// ─────────────────────────────────────────────────────────────────────────────
// #1187 packet 004 blocker 2: the accepted numeric quality mapping is defined
// OUTSIDE the protocol guard because it is pure wire→domain translation with no
// dependency on the MQTT client.  Keeping one definition means the MQTT-enabled
// and MQTT-disabled builds can never drift apart on it.
// ─────────────────────────────────────────────────────────────────────────────
namespace huayan::adapters::mqtt_bridge {

namespace {

/// Accepted legacy numeric semantics: the numeric quality field is
/// reverse-scaled — `>=192` is Bad, `64..191` is Uncertain and anything below
/// that is Good.  A quality TEXT value overrides this entirely (see
/// parseWireTag), so only the numeric path is decided here.
int normalizeQuality(long long raw)
{
    if (raw >= 192)
        return static_cast<int>(runtime::messaging::TagQuality::Bad);
    if (raw >= 64)
        return static_cast<int>(runtime::messaging::TagQuality::Uncertain);
    return static_cast<int>(runtime::messaging::TagQuality::Good);
}

/// MQTT 3.1.1 [MQTT-3.1.3-5]: a broker MUST accept 1..23-byte client ids made
/// only of [0-9A-Za-z]. The previous form (`huayan-runtime-<decimal>-<gen>`)
/// exceeded 23 bytes and contained '-', and its per-adapter generation restarted
/// at 1 in every process/instance — so two adapters in one process, or two
/// processes, could present the SAME id and be kicked off by any conforming
/// broker. Identity must therefore be per *client instance*, not per process,
/// and must stay within the interoperable alphabet/length envelope.
///
/// The identity is NOT an authentication/authorization token: it is only a
/// transport-session discriminator.  High-entropy bytes from the OS CSPRNG are
/// base32-encoded (Crockford alphabet, all [0-9A-HJKMNP-TV-Z]) and prefixed with
/// "HY": 2 + 16 = 18 bytes, well inside 23.  Fast restart/concurrent processes
/// are protected by the CSPRNG; an in-process monotonic nonce is mixed in so two
/// instances created in the same tick still differ.  Collisions are made
/// astronomically unlikely, never claimed impossible.
constexpr char kClientIdAlphabet[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
constexpr std::size_t kClientIdRandomBytes = 10;  // 80 bits -> 16 base32 chars
constexpr std::size_t kClientIdLength = 2 + 16;   // "HY" + 16

std::string encodeClientId(const unsigned char *bytes, std::size_t count)
{
    // Fixed-width base32: `count*8` bits -> ceil(bits/5) chars, most-significant
    // group first. With count==10 this emits exactly 16 chars; adding "HY"
    // yields 18 bytes, inside MQTT 3.1.1's 23-byte interoperable envelope.
    std::string id("HY");
    id.reserve(kClientIdLength);
    const std::size_t totalBits = count * 8;
    for (std::size_t bit = totalBits; bit >= 5; bit -= 5) {
        unsigned int group = 0;
        for (int b = 0; b < 5; ++b) {
            const std::size_t pos = bit - 1 - static_cast<std::size_t>(b);
            group = (group << 1)
                    | ((bytes[pos / 8] >> (pos % 8)) & 0x1u);
        }
        id.push_back(kClientIdAlphabet[group & 0x1Fu]);
    }
    return id;
}

/// Fresh per-instance identity. Uses std::random_device (OS CSPRNG on Windows
/// and the other supported platforms) mixed with a per-module monotonic nonce.
std::string makeInstanceClientId()
{
    static std::atomic<unsigned long long> nonce{0};
    const unsigned long long n = nonce.fetch_add(1, std::memory_order_relaxed);

    unsigned char bytes[kClientIdRandomBytes] = {};
    std::random_device rd;
    for (std::size_t i = 0; i < kClientIdRandomBytes; ++i)
        bytes[i] = static_cast<unsigned char>(rd() & 0xFF);

    // Defensive mix with time/pid/address: even a weak random_device cannot make
    // two simultaneous instances converge on one identity.
    const std::uint64_t now = static_cast<std::uint64_t>(
        std::chrono::steady_clock::now().time_since_epoch().count());
    bytes[0] ^= static_cast<unsigned char>(now);
    bytes[1] ^= static_cast<unsigned char>(now >> 8);
#if defined(_WIN32)
    const unsigned pid = _getpid();
#else
    const unsigned pid = static_cast<unsigned>(getpid());
#endif
    bytes[2] ^= static_cast<unsigned char>(pid);
    bytes[3] ^= static_cast<unsigned char>(pid >> 8);
    bytes[4] ^= static_cast<unsigned char>(
        reinterpret_cast<std::uintptr_t>(bytes) & 0xFF);

    // Mix the monotonic nonce into the low entropy bytes: two instances created
    // in the same tick, even from a degenerate random_device, still differ.
    for (std::size_t i = 0; i < sizeof(n) && i < kClientIdRandomBytes; ++i)
        bytes[i] ^= static_cast<unsigned char>(n >> (i * 8));

    return encodeClientId(bytes, kClientIdRandomBytes);
}

}  // namespace

}  // namespace huayan::adapters::mqtt_bridge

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
/// Paho's `MQTTAsync_connectOptions.connectTimeout` is expressed in **seconds**
/// (the library documents it as "the number of seconds to allow for the
/// connection attempt").  Packet 004 blocker 1: the previous value fed a
/// millisecond constant into that field, so a 4 s budget silently became a
/// ~66 minute one and the terminal-failure expectation was never observable.
constexpr int kConnectTimeoutSeconds = 5;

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

/// #1187 blocker 5: the namespace this boundary subscribes to for controlled
/// action completions.  A result arriving here is still not trusted — it must
/// echo the correlation identity this adapter issued (see deliverActionOutcome).
constexpr const char *kActionResultPrefix = "huayan/v1/action/result/";

bool isActionResultTopic(const std::string &topic)
{
    static const std::string prefix = kActionResultPrefix;
    return topic.rfind(prefix, 0) == 0;
}

/// #1187 blocker 7: accepted `_sys` health vocabulary (`status=ok/starting/...`)
/// with type inference, so a discovered source reports the state it asserted
/// rather than an unconditional Connected.
msg::ConnectionState connectionStateFromToken(const std::string &token)
{
    if (token.empty())
        return msg::ConnectionState::Unknown;
    if (token == "ok" || token == "Ok" || token == "OK"
        || token == "Connected" || token == "connected" || token == "online"
        || token == "running" || token == "healthy")
        return msg::ConnectionState::Connected;
    if (token == "starting" || token == "Starting" || token == "connecting"
        || token == "Connecting" || token == "initialising"
        || token == "initializing")
        return msg::ConnectionState::Connecting;
    if (token == "Disconnected" || token == "disconnected" || token == "offline"
        || token == "stopped" || token == "Stopped" || token == "idle")
        return msg::ConnectionState::Disconnected;
    if (token == "Error" || token == "error" || token == "failed"
        || token == "Failed")
        return msg::ConnectionState::Error;
    return msg::ConnectionState::Unknown;
}

/// #1187 blocker 7: source type inference.  Everything this boundary projects is
/// carried over MQTT, so an absent `type` is inferred from the transport rather
/// than left blank or hardcoded per call site.
std::string inferSourceType(const std::string &topic)
{
    (void)topic;
    return std::string("mqtt");
}

}  // namespace

struct HyMqttRuntimeAdapter::Impl {
    explicit Impl(std::shared_ptr<const std::set<std::string>> domain)
        : acceptedTagDomain(std::move(domain)) {}

    // Immutable for the adapter lifetime. A network callback never consults
    // Qt objects or an authority that can change under it.
    const std::shared_ptr<const std::set<std::string>> acceptedTagDomain;

    /// #1187 blocker 1: the *immutable* identity of one connect attempt.  Every
    /// trampoline is registered with its own context, so a late callback learns
    /// which attempt it belongs to from the context itself and never from the
    /// adapter's mutable current generation.
    struct AttemptContext {
        std::int64_t generation{0};
        Impl *impl{nullptr};
    };

    /// #1187 blocker 1: identity of one issued subscription.  Keeping the topic
    /// and its parent attempt together means a late ack can be attributed to the
    /// exact request that produced it.
    struct SubscribeContext {
        std::shared_ptr<AttemptContext> attempt;
        std::string topic;
    };

    MQTTAsync client{nullptr};
    /// Per-instance MQTT client identity, minted once at construction and reused
    /// across this adapter's reconnect lifecycle. Distinct from the session
    /// `generation` (which only guards stale callbacks). Alphanumeric, <=23B.
    const std::string clientId{makeInstanceClientId()};
    /// Back-reference so a wire-parsed action result can be routed through the
    /// public controlled projection (never to a sink directly).
    HyMqttRuntimeAdapter *owner{nullptr};

    // ── sink lifetime (#1187 blocker 8) ─────────────────────────────────
    /// Projections are registered and read under their own lock so a transport
    /// callback can never read a half-updated std::function while the owning
    /// thread rewires or detaches it.
    mutable std::mutex sinkMutex;
    IRuntimeMessagingPort::TagSink tagSink;
    IRuntimeMessagingPort::SourceSink sourceSink;
    IRuntimeMessagingPort::StateSink stateSink;
    IRuntimeMessagingPort::ActionOutcomeSink actionOutcomeSink;

    std::atomic<bool> connected{false};
    std::atomic<int> generation{0};
    /// Identity actually handed to MQTTAsync_create for diagnostics/regression.
    std::string lastClientId;
    /// Explicit dev/test mock selection.  Default false: mock is NEVER inferred
    /// from a missing transport or an unavailable broker (#1187 req. 3).
    std::atomic<bool> mockSelected{false};
    std::string brokerUrl;
    /// Terminal/observed connection state; written only by emitState().
    std::atomic<msg::ConnectionState> observedState{msg::ConnectionState::Unknown};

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
    /// Live attempt identity (raw pointer into `attemptPool`).  Kept only for
    /// introspection/teardown wiring; callbacks use their own context.
    std::shared_ptr<AttemptContext> currentAttempt;
    /// Keeps every callback identity alive for the lifetime of this handle,
    /// including synchronous failure callbacks during MQTTAsync_destroy.
    /// A retired handle leaves no identities in these registries.
    std::list<std::shared_ptr<AttemptContext>> attemptPool;
    std::list<std::shared_ptr<SubscribeContext>> subscribePool;

    /// #1187 blocker 6: the context registries are touched both by the library's
    /// callback threads (`retain`) and by the thread driving connect/disconnect
    /// (registration), so every access is serialised through one dedicated
    /// mutex.  It is deliberately NOT `m_mutex`, which the owning thread holds
    /// across connect/disconnect while callbacks may be running.
    mutable std::mutex registryMutex;

    void registerAttempt(const std::shared_ptr<AttemptContext> &context,
                         bool current = false)
    {
        std::lock_guard<std::mutex> lock(registryMutex);
        attemptPool.push_back(context);
        if (current)
            currentAttempt = context;
    }

    void resetCurrentAttempt()
    {
        std::lock_guard<std::mutex> lock(registryMutex);
        currentAttempt.reset();
    }

    /// Owner lifecycle only (m_mutex held). Locked Paho C 4a939ddb removes this
    /// handle and its response/command queues under mqttasync_mutex; it may
    /// synchronously invoke pending callbacks in freeResponses/freeCommands.
    /// Those callbacks can acquire registryMutex, so never hold it over destroy.
    /// Once destroy returns, neither background loop can find this handle.
    /// The existing port epoch still rejects events already projected/queued.
    void destroyClientAndReleaseContexts()
    {
        if (client)
            MQTTAsync_destroy(&client);
        client = nullptr;
        std::lock_guard<std::mutex> lock(registryMutex);
        currentAttempt.reset();
        subscribePool.clear();
        attemptPool.clear();
    }

    void registerSubscription(const std::shared_ptr<SubscribeContext> &context)
    {
        std::lock_guard<std::mutex> lock(registryMutex);
        subscribePool.push_back(context);
    }

    /// Resolve the owning shared identity of a raw callback context.  Every
    /// context handed to paho is kept in a pool until its handle is destroyed,
    /// so this lookup always succeeds and a trampoline can extend the exact
    /// identity it was registered with instead of inferring it.
    std::shared_ptr<AttemptContext> retain(AttemptContext *raw) const
    {
        if (raw == nullptr)
            return nullptr;
        std::lock_guard<std::mutex> lock(registryMutex);
        for (const auto &entry : attemptPool) {
            if (entry.get() == raw)
                return entry;
        }
        return nullptr;
    }

    // ── #1187 blocker 3: deterministic sink quiescence ───────────────────
    /// Number of projections copied out of the registry whose callable has not
    /// returned yet.  Detaching waits for this to reach zero, so a callback that
    /// already copied the old `[this]` callable can never invoke it after the
    /// detach has returned (and therefore never after object destruction).
    std::atomic<int> sinkInFlight{0};
    std::mutex sinkIdleMutex;
    std::condition_variable sinkIdleCv;

    void sinkEnter() { sinkInFlight.fetch_add(1); }

    void sinkLeave()
    {
        std::lock_guard<std::mutex> lock(sinkIdleMutex);
        if (sinkInFlight.fetch_sub(1) == 1)
            sinkIdleCv.notify_all();
    }

    /// Block until every projection copied before this call has returned.
    void waitForSinkQuiescence()
    {
        std::unique_lock<std::mutex> lock(sinkIdleMutex);
        sinkIdleCv.wait(lock, [this] { return sinkInFlight.load() == 0; });
    }

    /// Packet 006: adopt-style RAII lease.  The admission itself (snapshot of a
    /// non-empty callable + in-flight registration) is performed atomically
    /// under `sinkMutex` by the admitSink*() helpers below; this lease only
    /// carries that already-counted admission and releases it exactly once on
    /// scope exit — including every early return or throw.
    struct SinkLease {
        Impl *impl{nullptr};

        explicit SinkLease(Impl *owner) : impl(owner) {}
        ~SinkLease()
        {
            if (impl)
                impl->sinkLeave();
        }
        SinkLease(const SinkLease &) = delete;
        SinkLease &operator=(const SinkLease &) = delete;
        SinkLease(SinkLease &&other) noexcept : impl(other.impl)
        {
            other.impl = nullptr;
        }
    };

    /// Packet 006 test hook: invoked while the registry lock is held, right
    /// after a projection has been snapshotted AND registered in flight.  It
    /// lets a regression attempt a detach deterministically inside the
    /// admission window instead of relying on timing.
    std::function<void()> admissionHook;

    /// Packet 006: atomically snapshot a non-empty projection and register that
    /// exact callable as in-flight, while holding the SAME `sinkMutex` that
    /// `detachSinks()` and the null setters take.  "Copied" and "counted" can
    /// therefore never be separated, which is what makes detach a lifetime
    /// barrier rather than a best-effort one.
    bool admitTagSink(IRuntimeMessagingPort::TagSink &out)
    {
        std::lock_guard<std::mutex> lock(sinkMutex);
        out = tagSink;
        if (!out)
            return false;
        sinkEnter();
        if (admissionHook)
            admissionHook();
        return true;
    }

    bool admitSourceSink(IRuntimeMessagingPort::SourceSink &out)
    {
        std::lock_guard<std::mutex> lock(sinkMutex);
        out = sourceSink;
        if (!out)
            return false;
        sinkEnter();
        if (admissionHook)
            admissionHook();
        return true;
    }

    bool admitStateSink(IRuntimeMessagingPort::StateSink &out)
    {
        std::lock_guard<std::mutex> lock(sinkMutex);
        out = stateSink;
        if (!out)
            return false;
        sinkEnter();
        if (admissionHook)
            admissionHook();
        return true;
    }

    bool admitActionOutcomeSink(IRuntimeMessagingPort::ActionOutcomeSink &out)
    {
        std::lock_guard<std::mutex> lock(sinkMutex);
        out = actionOutcomeSink;
        if (!out)
            return false;
        sinkEnter();
        if (admissionHook)
            admissionHook();
        return true;
    }
    /// Test seam: observable lifecycle counters (never exposed to UI).
    std::atomic<int> connectSuccessCallbacks{0};
    std::atomic<int> connectFailureCallbacks{0};
    std::atomic<int> subscribeFailures{0};
    /// R2-2: number of admitted in-flight callbacks/operations.
    std::atomic<int> inFlightOperations{0};
    /// R2-2: set once the adapter is shutting down; all emissions are dropped
    /// after this so no sink runs against a torn-down session.
    std::atomic<bool> shuttingDown{false};
    /// R2-2: count of callbacks ignored because they carried a stale generation.
    std::atomic<int> staleCallbacksIgnored{0};

    // ── deterministic teardown (#1187 blocker 2) ────────────────────────
    /// Set to false just before a disconnect is requested, and back to true by
    /// the library's disconnect-completion callback.  `drainInFlight()` waits on
    /// this event instead of a fixed timeout.
    std::atomic<bool> teardownComplete{true};
    std::mutex teardownMutex;
    std::condition_variable teardownCv;

    // ── action results (#1187 blocker 5) ────────────────────────────────
    std::atomic<int> actionResultsReceived{0};
    std::atomic<int> actionResultsRejected{0};

    /// Emit a state transition unless the adapter is shutting down (R2-2).
    /// The observed state is recorded here and nowhere else, so a caller can
    /// always distinguish "requested" from "observed".
    void emitState(msg::ConnectionState s)
    {
        if (shuttingDown.load())
            return;   // no sink may run against a torn-down session
        observedState.store(s);
        if (shuttingDown.load())
            return;
        IRuntimeMessagingPort::StateSink sink;
        if (!admitStateSink(sink))     // packet 006: atomic snapshot+admission
            return;
        const SinkLease lease(this);   // adopts the admission, releases once
        sink(s);
    }

    /// #1187 blocker 4: a subscription set is all-or-nothing.  Any failure that
    /// leaves no acknowledgement outstanding must terminate the attempt here,
    /// otherwise a synchronously rejected subscribe settles with no terminal
    /// state at all.
    void failSubscriptions()
    {
        if (shuttingDown.load())
            return;
        subscribed.store(false);
        connected.store(false);
        connectSucceeded.store(false);
        connectFailed.store(true);
        emitState(msg::ConnectionState::Error);
    }

    /// R2-5: the wire payload is JSON `{value, quality, timestamp}` (with the
    /// short aliases `v/q/ts` and `qualityText/qt` accepted).  A malformed or
    /// value-less payload must NOT become `0 + Good`: quality is reported Bad
    /// and the last known value is preserved instead of inventing one.
    void emitTag(const std::string &topic, const std::string &payload, bool retainedReplay = false)
    {
        if (shuttingDown.load())
            return;
        // Packet 005 blocker 1: resolve the route BEFORE admitting the
        // projection, so a non-matching topic can never pin teardown.
        const std::string tagPath = tagPathFromTopic(topic);
        if (tagPath.empty()
            || (acceptedTagDomain && !acceptedTagDomain->contains(tagPath)))
            return; // no sink admission, parse, cache or owner-queue entry
        IRuntimeMessagingPort::TagSink sink;
        if (!admitTagSink(sink))       // packet 006: atomic snapshot+admission
            return;
        const SinkLease lease(this);   // adopts the admission, releases once

        msg::TagUpdate update;
        update.tagPath = tagPath;
        update.retainedReplay = retainedReplay;

        const std::optional<WireTag> wire = acceptedTagDomain
            ? parseScopedWireTag(payload) : parseWireTag(payload);
        update.validPayload = wire.has_value();
        if (!wire.has_value()) {
            // Deterministic malformed-payload handling: never fabricate 0/Good.
            update.quality = static_cast<int>(msg::TagQuality::Bad);
            // A scoped Runtime owner handles malformed input using its actual
            // accepted current value. Legacy raw consumers retain the former
            // compatibility fallback; the scoped adapter keeps no value cache.
            if (!acceptedTagDomain)
                update.value = lastKnownValue(tagPath);   // may stay 0 + Bad
        } else {
            update.value = wire->value;
            update.quality = wire->quality;
            // The scoped authority consumes source time in milliseconds; zero
            // is the explicit absence of source time, not a fabricated epoch.
            // Preserve the existing raw-port seconds fallback for compatibility.
            update.timestamp = acceptedTagDomain ? wire->timestamp
                : (wire->timestamp != 0 ? wire->timestamp : nowSeconds());
        }
        if (!acceptedTagDomain)
            rememberValue(tagPath, update.value);
        sink(update);
    }

    /// R2-5: `_sys/*` health payload carries the real state/name/type; it must
    /// not be flattened into an unconditional Connected/"mqtt" source.
    void emitSource(const std::string &topic, const std::string &payload)
    {
        if (shuttingDown.load())
            return;
        // Packet 005 blocker 1: same route-before-admission rule as emitTag.
        const std::string fallbackName = sourceNameFromTopic(topic);
        if (fallbackName.empty())
            return;
        IRuntimeMessagingPort::SourceSink sink;
        if (!admitSourceSink(sink))    // packet 006: atomic snapshot+admission
            return;
        const SinkLease lease(this);   // adopts the admission, releases once

        msg::SourceUpdate update;
        const std::optional<WireSource> wire = parseWireSource(payload);
        if (wire.has_value()) {
            update.name = wire->name.empty() ? fallbackName : wire->name;
            update.type = wire->type.empty() ? inferSourceType(topic) : wire->type;
            update.state = wire->state;
        } else {
            // Unknown/absent health body: report the source without claiming a
            // healthy Connected state it did not assert.
            update.name = fallbackName;
            update.type = inferSourceType(topic);
            update.state = msg::ConnectionState::Unknown;
        }
        sink(update);
    }

    /// #1187 blocker 5: parse an `action/result` wire body and route it through
    /// the public controlled projection.  Nothing is completed here — the
    /// generation + correlation binding is enforced by deliverActionOutcome().
    void ingestActionResult(const std::string &payload)
    {
        const std::optional<WireResult> wire = parseWireActionResult(payload);
        if (!wire.has_value() || !owner) {
            actionResultsRejected.fetch_add(1);
            return;
        }
        // Packet 004 blocker 4: a result without an explicit generation is NOT
        // promoted to the current session.  It is mechanically bound to the
        // generation its correlation was minted under, and an unknown
        // correlation is discarded outright — so a delayed result belonging to a
        // superseded session can never be read as current.
        const std::int64_t boundGeneration =
            owner->boundGenerationFor(wire->correlationId);
        if (boundGeneration < 0) {
            actionResultsRejected.fetch_add(1);
            return;
        }
        if (wire->hasGeneration && wire->generation != boundGeneration) {
            actionResultsRejected.fetch_add(1);
            return;
        }
        msg::ActionOutcome outcome;
        outcome.actionId = wire->actionId;
        outcome.correlationId = wire->correlationId;
        outcome.success = wire->success;
        outcome.message = wire->message;
        outcome.generation = boundGeneration;
        owner->deliverActionOutcome(outcome);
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
    struct WireResult {
        std::string actionId;
        std::string correlationId;
        bool success{false};
        std::string message;
        std::int64_t generation{0};
        bool hasGeneration{false};
    };

    static bool jsonNumber(const std::string &json, const char *primary,
                           const char *alias, double &out);
    static bool jsonInt(const std::string &json, const char *primary,
                        const char *alias, long long &out);
    static bool jsonBool(const std::string &json, const char *primary,
                         const char *alias, bool &out);
    static std::string jsonString(const std::string &json, const char *primary,
                                  const char *alias);
    static std::optional<WireTag> parseWireTag(const std::string &payload);
    static std::optional<WireTag> parseScopedWireTag(const std::string &payload);
    static std::optional<WireSource> parseWireSource(const std::string &payload);
    static std::optional<WireResult> parseWireActionResult(
        const std::string &payload);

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

bool HyMqttRuntimeAdapter::Impl::jsonBool(const std::string &json,
                                          const char *primary,
                                          const char *alias, bool &out)
{
    for (const char *key : {primary, alias}) {
        if (!key)
            continue;
        const std::size_t pos = findFieldValue(json, key);
        if (pos == std::string::npos)
            continue;
        const std::string rest = json.substr(pos);
        if (rest.rfind("true", 0) == 0 || rest.rfind("\"true\"", 0) == 0
            || rest.rfind("\"ok\"", 0) == 0
            || rest.rfind("\"success\"", 0) == 0) {
            out = true;
            return true;
        }
        if (rest.rfind("false", 0) == 0 || rest.rfind("\"false\"", 0) == 0
            || rest.rfind("\"failed\"", 0) == 0
            || rest.rfind("\"error\"", 0) == 0) {
            out = false;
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
    // #1177: a sample with no quality assertion is UNKNOWN, never Good.
    // The frozen scene layer already refuses to promote missing quality to
    // Good; the adapter must project the same truth so the canonical
    // sampleQuality field cannot claim a certainty the wire never asserted.
    tag.quality = static_cast<int>(msg::TagQuality::Uncertain);

    long long quality = 0;
    if (jsonInt(payload, "quality", "q", quality))
        tag.quality = normalizeQuality(quality);   // blocker 7: accepted ranges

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

// Only the admitted Runtime tag path requires a complete JSON object and a
// genuine top-level finite number. Reuse the repository's locked parser;
// leave historical raw/source/action paths unchanged.
std::optional<HyMqttRuntimeAdapter::Impl::WireTag>
HyMqttRuntimeAdapter::Impl::parseScopedWireTag(const std::string &payload)
{
    // The parser's stream terminator must not hide trailing non-JSON bytes.
    if (payload.find('\0') != std::string::npos)
        return std::nullopt;
    rapidjson::Document document;
    document.Parse<rapidjson::kParseValidateEncodingFlag
                   | rapidjson::kParseIterativeFlag
                   | rapidjson::kParseFullPrecisionFlag>(
        payload.data(), payload.size());
    if (document.HasParseError() || !document.IsObject())
        return std::nullopt;

    // Duplicate recognized names make the assertion ambiguous. Canonical
    // fields retain their established precedence over the compatible aliases.
    auto member = [&](const char *key, const char *alias,
                      const auto &valid, bool &ok) -> const rapidjson::Value * {
        const rapidjson::Value *primary = nullptr;
        const rapidjson::Value *secondary = nullptr;
        for (auto it = document.MemberBegin(); it != document.MemberEnd(); ++it) {
            const std::string_view name(it->name.GetString(), it->name.GetStringLength());
            const bool isPrimary = name == key;
            if (!isPrimary && name != alias)
                continue;
            auto &slot = isPrimary ? primary : secondary;
            if (slot || !valid(it->value)) {
                ok = false;
                return nullptr;
            }
            slot = &it->value;
        }
        return primary ? primary : secondary;
    };
    const auto finiteNumber = [](const rapidjson::Value &v) {
        return v.IsNumber() && std::isfinite(v.GetDouble());
    };
    // JSON integral numbers such as 1.0/1e0 remain legitimate. A double
    // integer outside its exact range is not an asserted integer timestamp.
    const auto integral = [](const rapidjson::Value &v) {
        if (v.IsInt64())
            return true;
        if (!v.IsDouble())
            return false;
        const double n = v.GetDouble();
        return std::isfinite(n) && std::trunc(n) == n
            && n >= -9007199254740991.0 && n <= 9007199254740991.0;
    };
    const auto asInteger = [](const rapidjson::Value &v) {
        return v.IsInt64() ? v.GetInt64()
                           : static_cast<std::int64_t>(v.GetDouble());
    };
    bool ok = true;
    const auto *number = member("value", "v", finiteNumber, ok);
    if (!ok || !number)
        return std::nullopt;
    WireTag tag;
    tag.value = number->GetDouble();
    tag.quality = static_cast<int>(msg::TagQuality::Uncertain);
    const auto *quality = member("quality", "q", integral, ok);
    if (!ok)
        return std::nullopt;
    if (quality)
        tag.quality = normalizeQuality(asInteger(*quality));
    const auto *qualityText = member("qualityText", "qt",
        [](const rapidjson::Value &v) { return v.IsString(); }, ok);
    if (!ok)
        return std::nullopt;
    if (qualityText) {
        const std::string_view text(qualityText->GetString(), qualityText->GetStringLength());
        if (text == "Bad")
            tag.quality = static_cast<int>(msg::TagQuality::Bad);
        else if (text == "Uncertain")
            tag.quality = static_cast<int>(msg::TagQuality::Uncertain);
        else if (text == "Good")
            tag.quality = static_cast<int>(msg::TagQuality::Good);
    }
    const auto *timestamp = member("timestamp", "ts", integral, ok);
    if (!ok)
        return std::nullopt;
    if (timestamp) {
        tag.timestamp = asInteger(*timestamp);
        if (tag.timestamp < 0)
            return std::nullopt;
    }
    return tag;
}

std::optional<HyMqttRuntimeAdapter::Impl::WireSource>
HyMqttRuntimeAdapter::Impl::parseWireSource(const std::string &payload)
{
    const std::string health = jsonString(payload, "health", "state");
    const std::string status = jsonString(payload, "status", nullptr);
    const std::string name = jsonString(payload, "name", nullptr);
    const std::string type = jsonString(payload, "type", nullptr);
    if (health.empty() && status.empty() && name.empty() && type.empty())
        return std::nullopt;   // no recognisable body

    WireSource src;
    src.name = name;
    src.type = type;
    // `health` is the canonical assertion; `status` is the accepted legacy
    // `_sys` vocabulary (`status=ok/starting/...`).  Both must be honoured and
    // neither may be flattened into an unconditional Connected state.
    const std::string token = health.empty() ? status : health;
    src.state = connectionStateFromToken(token);
    return src;
}

std::optional<HyMqttRuntimeAdapter::Impl::WireResult>
HyMqttRuntimeAdapter::Impl::parseWireActionResult(const std::string &payload)
{
    WireResult result;
    result.correlationId = jsonString(payload, "correlationId", "corr");
    result.actionId = jsonString(payload, "actionId", nullptr);
    if (result.correlationId.empty())
        return std::nullopt;   // a completion without an identity is unusable

    bool flag = false;
    if (jsonBool(payload, "success", nullptr, flag))
        result.success = flag;
    else if (jsonBool(payload, "ok", nullptr, flag))
        result.success = flag;
    else {
        const std::string status = jsonString(payload, "status", nullptr);
        result.success = (status == "ok" || status == "OK"
                          || status == "success" || status == "succeeded");
    }
    result.message = jsonString(payload, "message", "detail");

    long long generation = 0;
    if (jsonInt(payload, "generation", "gen", generation)) {
        result.generation = static_cast<std::int64_t>(generation);
        result.hasGeneration = true;
    }
    return result;
}

namespace {

using Impl = HyMqttRuntimeAdapter::Impl;
using AttemptContext = Impl::AttemptContext;
using SubscribeContext = Impl::SubscribeContext;

/// Canonical topics owned by this boundary, subscribed only after a confirmed
/// connection (R2-1).  The action-result namespace is part of the same session
/// so a real completion arrives through the controlled path (blocker 5).
constexpr const char *kTagTopic = "huayan/v1/tags/#";
constexpr const char *kDiscoveryTopic = "_sys/discovery/#";
constexpr const char *kHealthTopic = "_sys/health/#";
constexpr const char *kActionTopic = "huayan/v1/action/result/#";

// Diagnostic only: the GUI may open a TCP/MQTT session before SUBACK.
// Opt in on the test machine to prove which asynchronous boundary was reached.
// No credentials, broker URI or live payloads are logged.
bool traceSubscriptions()
{
    static const bool enabled = [] {
        const char *v = std::getenv("HUAYAN_MQTT_TRACE_SUBSCRIPTIONS");
        return v && std::strcmp(v, "1") == 0;
    }();
    return enabled;
}

/// #1187 blocker 1: RAII guard proving a callback belongs to the attempt it was
/// registered with.  The identity comes from the *immutable* context handed to
/// paho; the mutable adapter generation is only consulted to decide whether
/// that attempt has since been superseded.
struct CallbackGuard {
    Impl *impl;
    std::int64_t attemptGeneration;
    bool valid;

    CallbackGuard(Impl *i, std::int64_t generation)
        : impl(i), attemptGeneration(generation),
          valid(i != nullptr && generation > 0 && !i->shuttingDown.load())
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
            && impl->generation.load() == attemptGeneration
            && !impl->shuttingDown.load();
    }
};

void onSubscribeSuccess(void *context, MQTTAsync_successData * /*response*/)
{
    auto *sub = static_cast<SubscribeContext *>(context);
    if (!sub || !sub->attempt)
        return;
    Impl *impl = sub->attempt->impl;
    if (!impl)
        return;
    CallbackGuard guard(impl, sub->attempt->generation);
    if (!guard.active()) {
        impl->staleCallbacksIgnored.fetch_add(1);
        return;
    }
    const int remaining = impl->pendingSubAcks.fetch_sub(1) - 1;
    if (traceSubscriptions()) {
        std::fprintf(stderr, "[mqtt-adapter] phase=SUBACK topic=%s generation=%lld remaining=%d\n",
                     sub->topic.c_str(), static_cast<long long>(sub->attempt->generation),
                     remaining);
    }
    if (remaining != 0)
        return;
    if (impl->failedSubAcks.load() == 0) {
        // All-or-nothing: only a complete subscription set is "subscribed".
        impl->subscribed.store(true);
        impl->connected.store(true);
        impl->connectSucceeded.store(true);
        impl->emitState(msg::ConnectionState::Connected);
    } else {
        // blocker 4: a partially acknowledged set must terminate
        // deterministically instead of settling in limbo.
        impl->failSubscriptions();
    }
}

void onSubscribeFailure(void *context, MQTTAsync_failureData *response)
{
    auto *sub = static_cast<SubscribeContext *>(context);
    if (!sub || !sub->attempt)
        return;
    Impl *impl = sub->attempt->impl;
    if (!impl)
        return;
    CallbackGuard guard(impl, sub->attempt->generation);
    if (!guard.active()) {
        impl->staleCallbacksIgnored.fetch_add(1);
        return;
    }
    impl->failedSubAcks.fetch_add(1);
    impl->subscribeFailures.fetch_add(1);
    impl->pendingSubAcks.fetch_sub(1);
    if (response && response->message)
        std::fprintf(stderr, "[mqtt-adapter] subscribe failed: %s\n",
                     response->message);
    // A failed subscription set is a deterministic transport error, never a
    // connected state with partially-live projections.
    impl->failSubscriptions();
}

/// Issue the canonical subscriptions for one attempt; every result is checked
/// (R2-1) and each acknowledgement is attributed to the request that made it.
void issueSubscriptions(Impl *impl,
                        const std::shared_ptr<AttemptContext> &attempt)
{
    const char *topics[] = {kTagTopic, kActionTopic, kDiscoveryTopic,
                            kHealthTopic};
    impl->pendingSubAcks.store(static_cast<int>(std::size(topics)));
    impl->failedSubAcks.store(0);
    impl->subscribed.store(false);
    for (const char *topic : topics) {
        auto sub = std::make_shared<SubscribeContext>();
        sub->attempt = attempt;
        sub->topic = topic;
        // The request identity must outlive the request so a late
        // acknowledgement can still be attributed to it (blocker 1); the
        // registry is shared with the owning thread (blocker 6).
        impl->registerSubscription(sub);
        MQTTAsync_responseOptions opts = MQTTAsync_responseOptions_initializer;
        opts.onSuccess = &onSubscribeSuccess;
        opts.onFailure = &onSubscribeFailure;
        opts.context = sub.get();
        const int rc = MQTTAsync_subscribe(impl->client, topic, kQos, &opts);
        if (traceSubscriptions()) {
            std::fprintf(stderr, "[mqtt-adapter] phase=SUBSCRIBE_DISPATCH topic=%s generation=%lld rc=%d\n",
                         topic, static_cast<long long>(attempt->generation), rc);
        }
        if (rc != MQTTASYNC_SUCCESS) {
            // A synchronous rejection produces no library callback at all, so it
            // is settled here rather than waiting for an acknowledgement that
            // can never arrive (blocker 4).
            impl->failedSubAcks.fetch_add(1);
            impl->subscribeFailures.fetch_add(1);
            impl->pendingSubAcks.fetch_sub(1);
        }
    }
    if (impl->failedSubAcks.load() > 0 && impl->pendingSubAcks.load() == 0)
        impl->failSubscriptions();
}

void onConnectSuccess(void *context, MQTTAsync_successData * /*response*/)
{
    auto *raw = static_cast<AttemptContext *>(context);
    if (!raw || !raw->impl)
        return;
    Impl *impl = raw->impl;
    const std::shared_ptr<AttemptContext> attempt = impl->retain(raw);
    if (!attempt)
        return;
    CallbackGuard guard(impl, attempt->generation);
    if (!guard.active()) {
        impl->staleCallbacksIgnored.fetch_add(1);
        return;
    }
    impl->connecting.store(false);
    impl->connectSucceeded.store(true);
    impl->connectSuccessCallbacks.fetch_add(1);
    if (traceSubscriptions()) {
        std::fprintf(stderr, "[mqtt-adapter] phase=CONNECT_CALLBACK generation=%lld\n",
                     static_cast<long long>(attempt->generation));
    }
    // Subscribe only now that the session is real; Connected is emitted once
    // the subscription set is confirmed (see onSubscribeSuccess).
    issueSubscriptions(impl, attempt);
}

void onConnectFailure(void *context, MQTTAsync_failureData *response)
{
    auto *raw = static_cast<AttemptContext *>(context);
    if (!raw || !raw->impl)
        return;
    Impl *impl = raw->impl;
    const std::shared_ptr<AttemptContext> attempt = impl->retain(raw);
    if (!attempt)
        return;
    CallbackGuard guard(impl, attempt->generation);
    if (!guard.active()) {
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
    impl->failSubscriptions();
}

void onConnectionLost(void *context, char *cause)
{
    auto *raw = static_cast<AttemptContext *>(context);
    if (traceSubscriptions()) {
        std::fprintf(stderr, "[mqtt-adapter] phase=ON_CONNECTION_LOST cause=%s\n",
                     cause ? cause : "(null)");
    }
    if (!raw || !raw->impl)
        return;
    Impl *impl = raw->impl;
    const std::shared_ptr<AttemptContext> attempt = impl->retain(raw);
    if (!attempt)
        return;
    CallbackGuard guard(impl, attempt->generation);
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

int onMessageArrived(void *context, char *topicName, int topicLen,
                     MQTTAsync_message *message)
{
    auto *raw = static_cast<AttemptContext *>(context);
    if (!raw || !raw->impl || !topicName || !message) {
        if (message)
            MQTTAsync_freeMessage(&message);
        if (topicName)
            MQTTAsync_free(topicName);
        return 1;
    }
    Impl *impl = raw->impl;
    CallbackGuard guard(impl, raw->generation);
    if (!guard.active()) {
        // R2-2: a message admitted before shutdown must not project into a
        // torn-down session.
        impl->staleCallbacksIgnored.fetch_add(1);
        MQTTAsync_freeMessage(&message);
        MQTTAsync_free(topicName);
        return 1;
    }
    // blocker 7: paho reports the exact topic length; honour it so a topic that
    // is not NUL-terminated inside the payload is still read correctly.
    const std::size_t length = topicLen > 0
        ? static_cast<std::size_t>(topicLen)
        : std::strlen(topicName);
    const std::string topic(topicName, length);
    const std::string payload(static_cast<const char *>(message->payload),
                              static_cast<std::size_t>(message->payloadlen));
    if (isActionResultTopic(topic)) {
        // blocker 5: a completion is parsed and routed through the controlled
        // projection; it is never applied to a sink from here.
        impl->ingestActionResult(payload);
    } else {
        impl->emitTag(topic, payload, message->retained != 0);
        impl->emitSource(topic, payload);
    }
    MQTTAsync_freeMessage(&message);
    MQTTAsync_free(topicName);
    return 1;
}

/// #1187 blocker 2: the library's own disconnect-completion event.  It only
/// signals the waiting teardown — the handle is destroyed by the owning thread,
/// never from inside a library callback, and never after a timed guess.
void onDisconnectComplete(void *context, MQTTAsync_successData * /*response*/)
{
    auto *raw = static_cast<AttemptContext *>(context);
    if (!raw || !raw->impl)
        return;
    Impl *impl = raw->impl;
    {
        std::lock_guard<std::mutex> lock(impl->teardownMutex);
        impl->teardownComplete.store(true);
    }
    impl->teardownCv.notify_all();
}

void onDisconnectFailed(void *context, MQTTAsync_failureData * /*response*/)
{
    onDisconnectComplete(context, nullptr);
}

}  // namespace

HyMqttRuntimeAdapter::HyMqttRuntimeAdapter() : m_impl(std::make_unique<Impl>(nullptr))
{
    // Wire-parsed results are routed through the public controlled projection.
    m_impl->owner = this;
}

HyMqttRuntimeAdapter::HyMqttRuntimeAdapter(
    std::shared_ptr<const std::set<std::string>> acceptedTagDomain)
    : m_impl(std::make_unique<Impl>(acceptedTagDomain ? std::move(acceptedTagDomain)
        : std::make_shared<const std::set<std::string>>()))
{
    m_impl->owner = this;
}

HyMqttRuntimeAdapter::~HyMqttRuntimeAdapter()
{
    // R2-2: mark shutting down first so no sink can run after teardown begins,
    // then disconnect (which invalidates the generation, drains and destroys).
    if (m_impl)
        m_impl->shuttingDown.store(true);
    disconnect();
}

// ── IRuntimeMessagingPort ───────────────────────────────────────────────

bool HyMqttRuntimeAdapter::connect(const std::string &brokerUrl)
{
    const auto eligibility = msg::qualifyMqttEndpoint(brokerUrl);
    if (eligibility != msg::MqttEndpointQualification::PlainSupported) {
        std::fprintf(stderr, "[mqtt-adapter] CONNECT_REJECTED reason=%s\n",
                     msg::mqttEndpointQualificationCode(eligibility));
        return false; // do not alter a live session, allocate a client, or retry
    }
    if (traceSubscriptions()) {
        std::fprintf(stderr, "[mqtt-adapter] phase=CONNECT_INVOKED generation=%lld\n",
                     static_cast<long long>(m_impl ? m_impl->generation.load() : -1));
    }
    std::lock_guard<std::mutex> lock(m_mutex);

    // The owning lifecycle must retire the previous handle first. Never
    // overwrite a live, connecting, failed or lost Paho client/context.
    if (m_impl->client)
        return false;

    const std::string url = normalizeBrokerUrl(brokerUrl);
    if (url.empty()) {
        // Fail closed: no broker configured.  Never fabricate data.
        m_impl->connected.store(false);
        m_impl->failSubscriptions();
        return false;
    }

    m_impl->brokerUrl = url;
    m_impl->connecting.store(true);
    m_impl->connectSucceeded.store(false);
    m_impl->connectFailed.store(false);
    m_impl->subscribed.store(false);
    m_impl->teardownComplete.store(true);
    m_impl->emitState(msg::ConnectionState::Connecting);

    const std::int64_t thisAttempt = m_impl->generation.fetch_add(1) + 1;

    // #1187 blocker 1: allocate the immutable identity of THIS attempt and hand
    // it to every callback; the context outlives the attempt so a late
    // trampoline can still prove which request it belongs to.
    auto attempt = std::make_shared<Impl::AttemptContext>();
    attempt->generation = thisAttempt;
    attempt->impl = m_impl.get();
    discardIssuedCorrelations();              // blockers 4/5: new session, new set

    // Stable per-instance identity across reconnect attempts: MQTT 3.1.1
    // cleanSession=1 semantics let the broker replace the prior session for the
    // same id without inheriting stale subscriptions. The generation above is
    // NOT part of the identity — it only invalidates late callbacks.
    const std::string &clientId = m_impl->clientId;
    m_impl->lastClientId = clientId;
    if (traceSubscriptions()) {
        std::fprintf(stderr, "[mqtt-adapter] phase=CLIENT_IDENTITY clientId=%s\n",
                     clientId.c_str());
    }

    int rc = MQTTAsync_create(&m_impl->client, url.c_str(), clientId.c_str(),
                              MQTTCLIENT_PERSISTENCE_NONE, nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        m_impl->connecting.store(false);
        m_impl->failSubscriptions();
        return false;
    }

    // No callback context is handed to Paho until create succeeds.
    m_impl->registerAttempt(attempt, true);
    rc = MQTTAsync_setCallbacks(m_impl->client, attempt.get(), &onConnectionLost,
                                &onMessageArrived, nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        m_impl->destroyClientAndReleaseContexts();
        m_impl->connecting.store(false);
        m_impl->failSubscriptions();
        return false;
    }

    MQTTAsync_connectOptions opts = MQTTAsync_connectOptions_initializer;
    opts.keepAliveInterval = 20;
    opts.cleansession = 1;
    opts.automaticReconnect = 0;   // lifecycle is decided by our callbacks
    opts.connectTimeout = kConnectTimeoutSeconds;   // packet 004 blocker 1
    opts.context = attempt.get();
    // R2-1: the real outcome arrives asynchronously.  `Connected` is emitted
    // only from onConnectSuccess + a confirmed subscription set.
    opts.onSuccess = &onConnectSuccess;
    opts.onFailure = &onConnectFailure;

    rc = MQTTAsync_connect(m_impl->client, &opts);
    if (rc != MQTTASYNC_SUCCESS) {
        m_impl->destroyClientAndReleaseContexts();
        m_impl->connected.store(false);
        m_impl->connecting.store(false);
        m_impl->failSubscriptions();
        return false;
    }

    // #1187 blocker 3: `true` means the request was successfully *initiated*.
    // Establishment is only ever reported by the callbacks (state sink, or
    // isConnected() after a confirmed subscription set); an initiation must
    // never be readable as a session.
    return true;
}

void HyMqttRuntimeAdapter::disconnect()
{
    if (traceSubscriptions()) {
        std::fprintf(stderr, "[mqtt-adapter] phase=DISCONNECT_INVOKED generation=%lld\n",
                     static_cast<long long>(m_impl ? m_impl->generation.load() : -1));
    }
    std::lock_guard<std::mutex> lock(m_mutex);

    // R2-2: invalidate the active generation BEFORE any handle destruction so
    // every callback still in flight is recognised as stale and ignored, and no
    // raw context can outlive the session.
    m_impl->generation.fetch_add(1);
    const bool wasConnected = m_impl->connected.load();
    const bool wasConnecting = m_impl->connecting.load();
    m_impl->resetCurrentAttempt();
    // Blockers 4/5: every correlation of the torn-down session dies with it, so
    // a delayed result can never be bound to the new session's generation.
    discardIssuedCorrelations();
    m_impl->connected.store(false);
    m_impl->connecting.store(false);
    m_impl->subscribed.store(false);
    m_impl->pendingSubAcks.store(0);
    m_impl->failedSubAcks.store(0);

    if (!m_impl->client) {
        m_impl->destroyClientAndReleaseContexts();
        m_impl->emitState(msg::ConnectionState::Disconnected);
        return;
    }

    if (wasConnected || wasConnecting) {
        // #1187 blocker 2: ask the library for the disconnect and wait for ITS
        // completion event.  The previous implementation slept for a fixed
        // budget and then destroyed the handle unconditionally; here the wait
        // ends on real library state, and destruction only happens afterwards.
        auto ctx = std::make_shared<Impl::AttemptContext>();
        ctx->generation = static_cast<std::int64_t>(m_impl->generation.load());
        ctx->impl = m_impl.get();
        m_impl->registerAttempt(ctx);          // blocker 6: registry is shared

        m_impl->teardownComplete.store(false);
        MQTTAsync_disconnectOptions opts =
            MQTTAsync_disconnectOptions_initializer;
        opts.onSuccess = &onDisconnectComplete;
        opts.onFailure = &onDisconnectFailed;
        opts.context = ctx.get();
        const int rc = MQTTAsync_disconnect(m_impl->client, &opts);
        if (rc == MQTTASYNC_SUCCESS) {
            // An accepted request always produces exactly one completion
            // callback (success or failure), so this terminates on the event.
            drainInFlight();
        } else {
            // The library refused the request, so no callback will arrive and
            // the client is already quiescent.
            m_impl->teardownComplete.store(true);
        }
    }

    m_impl->destroyClientAndReleaseContexts();
    m_impl->emitState(msg::ConnectionState::Disconnected);
}

void HyMqttRuntimeAdapter::drainInFlight() noexcept
{
    // #1187 blocker 2: deterministic teardown.  Waiting on the library's own
    // disconnect-completion event replaces the earlier bounded sleep followed by
    // an unconditional destroy, so the handle is only freed once paho can no
    // longer deliver a callback for it and no callback context can dangle.
    std::unique_lock<std::mutex> lock(m_impl->teardownMutex);
    m_impl->teardownCv.wait(lock, [this] {
        return m_impl->teardownComplete.load();
    });
}

bool HyMqttRuntimeAdapter::isConnected() const
{
    return m_impl && m_impl->connected.load();
}

msg::CommandResult HyMqttRuntimeAdapter::publish(
    const msg::PublishCommand &command)
{
    msg::CommandResult result;
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_impl || !m_impl->client || !m_impl->connected.load()) {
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

    const int rc = MQTTAsync_sendMessage(m_impl->client, topic.c_str(), &message,
                                         nullptr);
    result.accepted = (rc == MQTTASYNC_SUCCESS);
    if (!result.accepted)
        result.detail = MQTTAsync_strerror(rc);
    return result;
}

void HyMqttRuntimeAdapter::setTagSink(TagSink sink)
{
    // #1187 blocker 8: registration uses the projection's own lock, so it can
    // never interleave with a transport callback reading the same std::function.
    const bool detaching = !sink;
    {
        std::lock_guard<std::mutex> lock(m_impl->sinkMutex);
        m_impl->tagSink = std::move(sink);
    }
    if (detaching)
        m_impl->waitForSinkQuiescence();
}

void HyMqttRuntimeAdapter::setSourceSink(SourceSink sink)
{
    const bool detaching = !sink;
    {
        std::lock_guard<std::mutex> lock(m_impl->sinkMutex);
        m_impl->sourceSink = std::move(sink);
    }
    if (detaching)
        m_impl->waitForSinkQuiescence();
}

void HyMqttRuntimeAdapter::setStateSink(StateSink sink)
{
    const bool detaching = !sink;
    {
        std::lock_guard<std::mutex> lock(m_impl->sinkMutex);
        m_impl->stateSink = std::move(sink);
    }
    if (detaching)
        m_impl->waitForSinkQuiescence();
}

void HyMqttRuntimeAdapter::setActionOutcomeSink(ActionOutcomeSink sink)
{
    const bool detaching = !sink;
    {
        std::lock_guard<std::mutex> lock(m_impl->sinkMutex);
        m_impl->actionOutcomeSink = std::move(sink);
    }
    if (detaching)
        m_impl->waitForSinkQuiescence();
}

void HyMqttRuntimeAdapter::detachSinks()
{
    // #1187 blocker 8: detaching is done under the projection lock so a callback
    // either observes the live projection or none at all — never a torn-down
    // std::function mid-call.
    {
        std::lock_guard<std::mutex> lock(m_impl->sinkMutex);
        m_impl->tagSink = nullptr;
        m_impl->sourceSink = nullptr;
        m_impl->stateSink = nullptr;
        m_impl->actionOutcomeSink = nullptr;
    }
    // Packet 004 blocker 3: clearing the registry is not enough on its own — a
    // callback may already hold a copy of the old `[this]` callable.  Waiting
    // for it to return before we report success is what makes detach
    // lifetime-safe: after this returns, no old projection can run again.
    m_impl->waitForSinkQuiescence();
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
///
/// #1187 blocker 6: the correlation identity travels INSIDE the wire body, so a
/// completion can be bound to this exact submission end-to-end instead of only
/// in-process.
std::string encodeActionBody(const msg::ActionCommand &command,
                             const std::string &correlationId)
{
    if (command.actionId.empty() || correlationId.empty())
        return {};

    std::string body = "{\"actionId\":\"" + jsonEscape(command.actionId)
        + "\",\"type\":\"" + jsonEscape(command.actionType)
        + "\",\"value\":" + std::to_string(command.value)
        + ",\"source\":\"" + jsonEscape(command.source)
        + "\",\"timestamp\":" + std::to_string(command.submittedAt);

    // #1187 blocker 6: the acceptance identity is part of the wire body, so the
    // completion can be bound to this exact submission end to end.
    body += std::string(R"(,"correlationId":")") + jsonEscape(correlationId)
        + std::string(R"(")");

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
    ticket.generation = m_impl
        ? static_cast<std::int64_t>(m_impl->generation.load()) : 0;

    if (mode == msg::CommandMode::Mock) {
        // Simulated success is legal ONLY here - an explicit mock selection.
        if (!m_impl->mockSelected.load()) {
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
    if (!m_impl->connected.load() || m_impl->client == nullptr) {
        ticket.accepted = false;
        ticket.detail = "no active broker session; action refused";
        return ticket;
    }

    // Topic construction + payload encoding are the adapter boundary's authority
    // (#1187 frozen requirement 5): the Runtime supplied typed parameters only,
    // and this is the ONLY place the outgoing wire body is produced.
    const std::string topic = "huayan/v1/action/" + command.area + "/"
        + command.device + "/" + command.tag;

    // #1187 blocker 6: the acceptance identity is minted BEFORE the body is
    // encoded so it can be carried on the wire and echoed by the completion.
    ticket.correlationId = nextCorrelationId();
    const std::string payload = encodeActionBody(command, ticket.correlationId);
    if (payload.empty()) {
        // No action identity => nothing transmissible.  Fail closed rather than
        // publishing a fabricated body.
        ticket.correlationId.clear();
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
    const int rc = MQTTAsync_sendMessage(m_impl->client, topic.c_str(), &message,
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
    return m_impl && m_impl->mockSelected.load();
}

void HyMqttRuntimeAdapter::setMockSelected(bool mock)
{
    if (m_impl)
        m_impl->mockSelected.store(mock);
}

std::int64_t HyMqttRuntimeAdapter::sessionGeneration() const
{
    return m_impl ? static_cast<std::int64_t>(m_impl->generation.load()) : 0;
}

void HyMqttRuntimeAdapter::deliverActionOutcome(
    const runtime::messaging::ActionOutcome &outcome)
{
    // Blockers 4/5 (packet 005 corrected): validation and consumption are ONE
    // atomic step, and the identity is erased only on a full match — so a stale
    // result cannot burn the identity that a later valid result needs.
    std::int64_t boundGeneration = 0;
    if (!consumeIssuedCorrelation(outcome.correlationId, outcome.generation,
                                  boundGeneration)) {
        m_impl->actionResultsRejected.fetch_add(1);
        return;
    }

    m_impl->actionResultsReceived.fetch_add(1);

    ActionOutcomeSink sink;
    if (!m_impl->admitActionOutcomeSink(sink))   // packet 006: atomic admission
        return;   // accepted, but no projection is registered to receive it
    const Impl::SinkLease lease(m_impl.get());   // adopts the admission
    sink(outcome);   // one-shot: the identity was consumed above
}

bool HyMqttRuntimeAdapter::isIssuedCorrelation(
    const std::string &correlationId) const
{
    return boundGenerationFor(correlationId) >= 0;
}

std::int64_t HyMqttRuntimeAdapter::boundGenerationFor(
    const std::string &correlationId) const
{
    if (correlationId.empty())
        return -1;
    // blocker 6: the issued map is shared with the callback thread, so every
    // read takes the same lock the mint path uses.
    std::lock_guard<std::mutex> lock(m_correlationMutex);
    const auto it = m_issuedCorrelations.find(correlationId);
    return it == m_issuedCorrelations.end() ? -1 : it->second;
}

bool HyMqttRuntimeAdapter::consumeIssuedCorrelation(
    const std::string &correlationId, std::int64_t expectedGeneration,
    std::int64_t &boundGeneration)
{
    if (correlationId.empty())
        return false;
    // Packet 005 blocker 2: validation and consumption are ONE atomic step, and
    // the identity is erased only on a full match.  A stale result (mismatched
    // generation) is rejected WITHOUT burning the identity, so the later first
    // valid result can still succeed exactly once.
    std::lock_guard<std::mutex> lock(m_correlationMutex);
    const auto it = m_issuedCorrelations.find(correlationId);
    if (it == m_issuedCorrelations.end())
        return false;
    if (it->second != expectedGeneration)
        return false;   // stale/mismatched: identity deliberately retained
    boundGeneration = it->second;
    m_issuedCorrelations.erase(it);   // one-shot: a duplicate cannot pass again
    return true;
}

void HyMqttRuntimeAdapter::discardIssuedCorrelations()
{
    std::lock_guard<std::mutex> lock(m_correlationMutex);
    m_issuedCorrelations.clear();
}

std::string HyMqttRuntimeAdapter::nextCorrelationId()
{
    std::lock_guard<std::mutex> lock(m_correlationMutex);
    const auto n = ++correlationCounter_;
    const std::int64_t generation =
        static_cast<std::int64_t>(m_impl->generation.load());
    const std::string id = "act-" + std::to_string(generation) + "-"
        + std::to_string(n);
    m_issuedCorrelations[id] = generation;   // mechanical correlation->generation
    return id;
}

int HyMqttRuntimeAdapter::issuedCorrelationCount() const
{
    std::lock_guard<std::mutex> lock(m_correlationMutex);
    return static_cast<int>(m_issuedCorrelations.size());
}

int HyMqttRuntimeAdapter::sessionGenerationCount() const
{
    return m_impl ? m_impl->generation.load() : 0;
}

// ── R2-1 test seams ─────────────────────────────────────────────────────────
int HyMqttRuntimeAdapter::connectSuccessCallbackCount() const
{
    return m_impl ? m_impl->connectSuccessCallbacks.load() : 0;
}

int HyMqttRuntimeAdapter::connectFailureCallbackCount() const
{
    return m_impl ? m_impl->connectFailureCallbacks.load() : 0;
}

int HyMqttRuntimeAdapter::subscribeFailureCount() const
{
    return m_impl ? m_impl->subscribeFailures.load() : 0;
}

bool HyMqttRuntimeAdapter::isSubscribed() const
{
    return m_impl && m_impl->subscribed.load();
}

// ── R2-2 test seams ─────────────────────────────────────────────────────────
int HyMqttRuntimeAdapter::staleCallbacksIgnoredCount() const
{
    return m_impl ? m_impl->staleCallbacksIgnored.load() : 0;
}

bool HyMqttRuntimeAdapter::isShuttingDown() const
{
    return m_impl && m_impl->shuttingDown.load();
}

// ── #1187 blocker 3/1/5 test seams ──────────────────────────────────────────
msg::ConnectionState HyMqttRuntimeAdapter::terminalState() const
{
    return m_impl ? m_impl->observedState.load() : msg::ConnectionState::Unknown;
}

int HyMqttRuntimeAdapter::actionResultReceivedCount() const
{
    return m_impl ? m_impl->actionResultsReceived.load() : 0;
}

int HyMqttRuntimeAdapter::actionResultRejectedCount() const
{
    return m_impl ? m_impl->actionResultsRejected.load() : 0;
}

std::int64_t HyMqttRuntimeAdapter::activeAttemptGeneration() const
{
    // The identity handed to callbacks — not the mutable generation counter.
    if (!m_impl)
        return 0;
    std::lock_guard<std::mutex> lock(m_impl->registryMutex);
    return m_impl->currentAttempt ? m_impl->currentAttempt->generation : 0;
}

int HyMqttRuntimeAdapter::callbackContextCountForSeam() const
{
    if (!m_impl)
        return 0;
    std::lock_guard<std::mutex> lock(m_impl->registryMutex);
    return static_cast<int>(m_impl->attemptPool.size() + m_impl->subscribePool.size());
}

int HyMqttRuntimeAdapter::acceptedQualityForSeam(long long rawQuality)
{
    return normalizeQuality(rawQuality);
}

std::string HyMqttRuntimeAdapter::encodeClientIdForSeam(const unsigned char *bytes,
                                                        std::size_t count)
{
    return encodeClientId(bytes, count);
}

std::string HyMqttRuntimeAdapter::clientIdForSeam() const
{
    return m_impl ? m_impl->clientId : std::string();
}

std::string HyMqttRuntimeAdapter::lastClientIdForSeam() const
{
    return m_impl ? m_impl->lastClientId : std::string();
}

void HyMqttRuntimeAdapter::ingestWireMessageForSeam(const std::string &topic,
                                                    const std::string &payload)
{
    if (!m_impl)
        return;
    if (isActionResultTopic(topic)) {
        m_impl->ingestActionResult(payload);
        return;
    }
    m_impl->emitTag(topic, payload);
    m_impl->emitSource(topic, payload);
}

int HyMqttRuntimeAdapter::sinkInFlightForSeam() const
{
    return m_impl ? m_impl->sinkInFlight.load() : 0;
}

std::string HyMqttRuntimeAdapter::issueLiveCorrelationForSeam()
{
    if (!m_impl)
        return std::string();
    return nextCorrelationId();
}

void HyMqttRuntimeAdapter::setAdmissionHookForSeam(std::function<void()> hook)
{
    if (!m_impl)
        return;
    // The hook is read under the same registry lock the admission path holds.
    std::lock_guard<std::mutex> lock(m_impl->sinkMutex);
    m_impl->admissionHook = std::move(hook);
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

HyMqttRuntimeAdapter::HyMqttRuntimeAdapter()
    : HyMqttRuntimeAdapter(nullptr) {}

HyMqttRuntimeAdapter::HyMqttRuntimeAdapter(
    std::shared_ptr<const std::set<std::string>> /*acceptedTagDomain*/)
    : m_impl(std::make_unique<Impl>()) {}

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
    if (m_impl)
        m_impl->tagSink = std::move(sink);
}

void HyMqttRuntimeAdapter::setSourceSink(SourceSink sink)
{
    if (m_impl)
        m_impl->sourceSink = std::move(sink);
}

void HyMqttRuntimeAdapter::setStateSink(StateSink sink)
{
    if (m_impl)
        m_impl->stateSink = std::move(sink);
}

void HyMqttRuntimeAdapter::setActionOutcomeSink(ActionOutcomeSink sink)
{
    if (m_impl)
        m_impl->actionOutcomeSink = std::move(sink);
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

void HyMqttRuntimeAdapter::detachSinks()
{
    if (!m_impl)
        return;
    m_impl->tagSink = nullptr;
    m_impl->sourceSink = nullptr;
    m_impl->stateSink = nullptr;
    m_impl->actionOutcomeSink = nullptr;
}

runtime::messaging::ConnectionState HyMqttRuntimeAdapter::terminalState() const
{
    // Without the protocol library no state is ever observed.
    return runtime::messaging::ConnectionState::Unknown;
}

int HyMqttRuntimeAdapter::actionResultReceivedCount() const
{
    return 0;
}

int HyMqttRuntimeAdapter::actionResultRejectedCount() const
{
    return 0;
}

std::int64_t HyMqttRuntimeAdapter::activeAttemptGeneration() const
{
    return 0;
}

int HyMqttRuntimeAdapter::callbackContextCountForSeam() const
{
    return 0;
}

int HyMqttRuntimeAdapter::acceptedQualityForSeam(long long rawQuality)
{
    // The accepted wire→domain mapping is transport independent, so the same
    // owner answers for an MQTT-disabled build.
    return normalizeQuality(rawQuality);
}

std::string HyMqttRuntimeAdapter::encodeClientIdForSeam(const unsigned char *bytes,
                                                        std::size_t count)
{
    // Encoding is transport independent; the same owner answers in this build.
    return encodeClientId(bytes, count);
}

std::string HyMqttRuntimeAdapter::clientIdForSeam() const
{
    // No transport: no client identity exists.
    return std::string();
}

std::string HyMqttRuntimeAdapter::lastClientIdForSeam() const
{
    // No transport: no client identity was ever issued.
    return std::string();
}

void HyMqttRuntimeAdapter::ingestWireMessageForSeam(const std::string &,
                                                    const std::string &)
{
    // No session exists in this build, so there is no wire path to drive.
}

int HyMqttRuntimeAdapter::sinkInFlightForSeam() const
{
    return 0;
}

std::string HyMqttRuntimeAdapter::issueLiveCorrelationForSeam()
{
    // No session can issue an identity in this build.
    return std::string();
}

void HyMqttRuntimeAdapter::setAdmissionHookForSeam(std::function<void()>)
{
    // No projection can be admitted without the protocol session.
}

bool HyMqttRuntimeAdapter::isIssuedCorrelation(const std::string &) const
{
    return false;
}

std::string HyMqttRuntimeAdapter::nextCorrelationId()
{
    return std::string();
}

}  // namespace huayan::adapters::mqtt_bridge
#endif  // HUAYAN_MQTT_ADAPTER
