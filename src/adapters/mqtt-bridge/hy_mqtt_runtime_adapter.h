#pragma once
/// Huayan — MQTT runtime adapter (owns the protocol session).
///
/// #1187: this is the approved adapter boundary that OWNS the MQTT session.
/// It implements the Runtime-side port `IRuntimeMessagingPort` so the Runtime
/// UI consumes only controlled projections/commands and never links a protocol
/// client.  The session uses the bundled **paho.mqtt.c** C API (the repository
/// vendors paho.mqtt.c, not paho.mqtt.cpp).
///
/// Failure policy: with no broker configured/reachable this adapter fails
/// closed and reports `Error`; it never fabricates tag data.

#include <huayan/runtime/messaging/IRuntimeMessagingPort.h>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>

namespace huayan::adapters::mqtt_bridge {

/// Owns one MQTT session through the paho.mqtt.c async client.
class HyMqttRuntimeAdapter final
    : public runtime::messaging::IRuntimeMessagingPort {
public:
    HyMqttRuntimeAdapter();
    /// Runtime composition supplies the exact immutable registered tag domain.
    /// An empty domain admits no tags; the default constructor retains the
    /// legacy raw-port compatibility path. Never replace an active domain.
    explicit HyMqttRuntimeAdapter(
        std::shared_ptr<const std::set<std::string>> acceptedTagDomain);
    ~HyMqttRuntimeAdapter() override;

    HyMqttRuntimeAdapter(const HyMqttRuntimeAdapter &) = delete;
    HyMqttRuntimeAdapter &operator=(const HyMqttRuntimeAdapter &) = delete;

    // ── IRuntimeMessagingPort ──
    /// #1187 blocker 3: `true` means the connect request was successfully
    /// *initiated* against the library.  It never means "connected": the
    /// terminal Connected/Error outcome is delivered through the state sink
    /// (and `isConnected()`), so a caller cannot mistake initiation for
    /// session establishment.
    bool connect(const std::string &brokerUrl) override;
    void disconnect() override;
    bool isConnected() const override;
    runtime::messaging::CommandResult publish(
        const runtime::messaging::PublishCommand &command) override;
    void setTagSink(TagSink sink) override;
    void setSourceSink(SourceSink sink) override;
    void setStateSink(StateSink sink) override;

    // ── control write-back (#1187) ──
    runtime::messaging::CommandResult submitAction(
        const runtime::messaging::ActionCommand &command,
        runtime::messaging::CommandMode mode) override;

    /// Submit and obtain the acceptance ticket (correlation identity).  The
    /// ticket's `accepted` is transmission admission only — completion must
    /// arrive through the action-outcome projection (R2-3/R2-4).
    runtime::messaging::CommandTicket submitActionTicket(
        const runtime::messaging::ActionCommand &command,
        runtime::messaging::CommandMode mode) override;

    /// Test seam: number of correlation ids this adapter has issued.
    int issuedCorrelationCount() const;
    bool isMockSelected() const override;
    std::int64_t sessionGeneration() const override;
    void setActionOutcomeSink(ActionOutcomeSink sink) override;

    /// #1187 blocker 8: detach every registered projection under its own lock
    /// so a late transport callback can never reach a torn-down sink.  Called
    /// by the destructor before the session is invalidated.
    void detachSinks();

    /// Test seam: select the explicit mock adapter (dev/test only).
    void setMockSelected(bool mock);

    /// Test seam: deliver a completion outcome, honouring stale-generation
    /// filtering (#1187 frozen requirement 5).
    void deliverActionOutcome(const runtime::messaging::ActionOutcome &outcome);

    /// Test seam: count of session generations started (never exposed to UI).
    int sessionGenerationCount() const;

    /// Test seam (R2-1): observable async lifecycle counters.
    int connectSuccessCallbackCount() const;
    int connectFailureCallbackCount() const;
    int subscribeFailureCount() const;
    /// Test seam (R2-1): true only after a confirmed connect + subscription set.
    bool isSubscribed() const;

    /// Test seam (R2-2): callbacks ignored because their generation was stale.
    int staleCallbacksIgnoredCount() const;
    /// Test seam (R2-2): true once shutdown has begun (no sink may run after).
    bool isShuttingDown() const;

    /// Test seam (#1187 blocker 3): the last terminal state the adapter decided.
    /// Initiation never mutates this; only a real callback / synchronous
    /// rejection does.
    runtime::messaging::ConnectionState terminalState() const;

    /// Test seam (#1187 blocker 5): action-result messages received from the
    /// wire and successfully bound to an issued correlation.
    int actionResultReceivedCount() const;
    /// Test seam (#1187 blocker 5): wire results rejected (stale generation or
    /// foreign correlation) — they must never complete a pending action.
    int actionResultRejectedCount() const;

    /// Test seam (#1187 blocker 1): generation carried by the live attempt
    /// context (the immutable callback identity), not the mutable counter.
    std::int64_t activeAttemptGeneration() const;

    /// Test seam: callback identities currently retained for a live/retiring
    /// handle. Zero after owner destruction, even when other clients remain.
    int callbackContextCountForSeam() const;

    /// Test seam (#1187 blocker 2 / packet 004): map a raw numeric wire quality
    /// onto the accepted domain quality value.  Exposed so the accepted
    /// semantics are provable behaviourally in both build configurations.
    static int acceptedQualityForSeam(long long rawQuality);

    /// Test seam (MQTT 3.1.1 identity): encode an arbitrary entropy byte buffer
    /// into an interoperable client id. The result is always 1..23 bytes of
    /// [0-9A-HJKMNP-TV-Z]; distinct buffers must produce distinct ids. Exposed
    /// so length/charset/uniqueness are provable without a live broker.
    static std::string encodeClientIdForSeam(const unsigned char *bytes,
                                             std::size_t count);
    /// Test seam: this instance's fixed identity, reused across reconnects.
    std::string clientIdForSeam() const;
    /// Test seam: the client id used by the most recent connect() attempt.
    std::string lastClientIdForSeam() const;

    /// Test seam (#1187 packet 005): drive the library's MessageArrived path
    /// with a raw topic/payload, exactly as the trampoline would.
    void ingestWireMessageForSeam(const std::string &topic,
                                  const std::string &payload);
    /// Test seam (#1187 packet 005): projections admitted but not yet returned.
    /// Must be 0 after any projection, including a non-matching one.
    int sinkInFlightForSeam() const;
    /// Test seam (#1187 packet 005): mint a live acceptance identity WITHOUT
    /// publishing, so stale/valid/duplicate completion ordering can be proven
    /// without a broker.  Returns the correlation id (empty when unavailable).
    std::string issueLiveCorrelationForSeam();

    /// Test seam (#1187 packet 006): install a hook invoked while the registry
    /// lock is held, immediately after a projection has been snapshotted AND
    /// registered in flight, so a regression can drive the admission window
    /// deterministically (no timing assumption).  Empty removes the hook.
    void setAdmissionHookForSeam(std::function<void()> hook);

    /// #1187 blocker 2: deterministic teardown.  Waits for the library's own
    /// disconnect-completion event (never a fixed sleep) so the handle is only
    /// destroyed once paho can no longer deliver a callback for it.
    void drainInFlight() noexcept;

    /// Callback trampolines (file-local in the .cpp) need access to Impl.
    struct Impl;

private:
    /// R2-4: mint the acceptance identity stamped on a submission and required
    /// on the matching completion.
    std::string nextCorrelationId();
    /// Test seam support: is this correlation one this adapter issued?
    bool isIssuedCorrelation(const std::string &correlationId) const;
    /// #1187 blocker 4: generation this correlation was minted under, or `-1`
    /// when the live session never issued it.  Binding a completion to the
    /// generation it was issued under removes the "a missing generation is
    /// assumed to be current" hole across sessions.
    std::int64_t boundGenerationFor(const std::string &correlationId) const;
    /// #1187 blocker 5 (packet 005 corrected): atomically validate the
    /// correlation AND its generation, erasing the identity only on a full
    /// match.  A stale result therefore never consumes the identity.
    bool consumeIssuedCorrelation(const std::string &correlationId,
                                  std::int64_t expectedGeneration,
                                  std::int64_t &boundGeneration);
    /// #1187 blocker 4/5: drop every correlation of a superseded session so a
    /// delayed result from an old session cannot be treated as current.
    void discardIssuedCorrelations();

    std::unique_ptr<Impl> m_impl;
    mutable std::mutex m_mutex;
    /// Correlations this adapter issued; a completion must reference one of
    /// them, so a foreign or stale result can never complete a command.
    mutable std::mutex m_correlationMutex;
    /// correlation id -> generation it was issued under (#1187 blocker 4/5).
    std::map<std::string, std::int64_t> m_issuedCorrelations;
    std::atomic<unsigned long long> correlationCounter_{0};
};

}  // namespace huayan::adapters::mqtt_bridge
