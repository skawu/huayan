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

#include <memory>
#include <mutex>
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

    /// Test seam: count of session generations started (never exposed to UI).
    int sessionGeneration() const;

    /// Callback trampolines (file-local in the .cpp) need access to Impl.
    struct Impl;

private:
    std::unique_ptr<Impl> impl_;
    mutable std::mutex mutex_;
};

}  // namespace huayan::adapters::mqtt_bridge
