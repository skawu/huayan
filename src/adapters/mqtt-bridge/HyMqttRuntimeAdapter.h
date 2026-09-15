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
#include <cstdint>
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
    ~HyMqttRuntimeAdapter() override;

    HyMqttRuntimeAdapter(const HyMqttRuntimeAdapter &) = delete;
    HyMqttRuntimeAdapter &operator=(const HyMqttRuntimeAdapter &) = delete;

    // ── IRuntimeMessagingPort ──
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

    /// Callback trampolines (file-local in the .cpp) need access to Impl.
    struct Impl;

    /// R2-2: bounded wait for admitted in-flight callbacks to observe the
    /// invalidated generation before the client handle is destroyed.
    void drainInFlight() noexcept;

private:
    /// R2-4: mint the acceptance identity stamped on a submission and required
    /// on the matching completion.
    std::string nextCorrelationId();

    std::unique_ptr<Impl> impl_;
    mutable std::mutex mutex_;
    /// Correlations this adapter issued; a completion must reference one of
    /// them, so a foreign or stale result can never complete a command.
    std::set<std::string> issuedCorrelations_;
    std::atomic<unsigned long long> correlationCounter_{0};
    mutable std::mutex correlationMutex_;
};

}  // namespace huayan::adapters::mqtt_bridge
