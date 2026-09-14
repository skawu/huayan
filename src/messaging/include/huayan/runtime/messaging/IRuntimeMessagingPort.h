#pragma once
/// Huayan — Runtime-side messaging port (protocol-free, Qt-free).
///
/// #1187: the Runtime UI must NOT own an MQTT broker session or parse MQTT
/// protocol frames.  It consumes this narrow port; the protocol session lives
/// behind the approved adapter boundary (`src/adapters/mqtt-bridge`) and is
/// injected through the composition root.
///
/// The port carries only *controlled runtime/messaging structures*; it exposes
/// no broker type, reconnect policy or wire parsing to the UI.
///
/// Failure policy (frozen by the Issue): with no broker/adapter available the
/// port must fail closed.  Implementations must never silently substitute mock
/// data for a real (requested) connection.

#include <cstdint>
#include <functional>
#include <string>

namespace huayan::runtime::messaging {

/// Connection state as observed by the Runtime (no protocol detail).
enum class ConnectionState { Disconnected, Connecting, Connected, Error };

/// A single tag data point projected from the adapter boundary.
struct TagUpdate {
    std::string  tagPath;
    double       value{0.0};
    /// 0=Good, 1=Bad, 2=Uncertain (OPC UA / Sparkplug B convention).
    int          quality{1};
    std::int64_t timestamp{0};
};

/// A producer/source health projection (adapter or service heartbeat).
struct SourceUpdate {
    std::string     name;
    std::string     type;   // "mqtt" | "modbus" | "opcua" | ...
    ConnectionState state{ConnectionState::Disconnected};
};

/// Command accepted by the adapter boundary.
struct PublishCommand {
    std::string tagPath;
    double      value{0.0};
};

/// Outcome of a command; failures are explicit, never silently dropped.
struct CommandResult {
    bool        accepted{false};
    std::string detail;
};

/// The Qt-free port the Runtime consumes.  The adapter boundary implements it.
class IRuntimeMessagingPort {
public:
    using TagSink    = std::function<void(const TagUpdate &)>;
    using SourceSink = std::function<void(const SourceUpdate &)>;
    using StateSink  = std::function<void(ConnectionState)>;

    virtual ~IRuntimeMessagingPort() = default;

    /// Establish the session.  `brokerUrl` is passed to the adapter; the
    /// Runtime never interprets it.  Returns false (fail closed) when no
    /// session can be established — never falls back to fabricated data.
    virtual bool connect(const std::string &brokerUrl) = 0;

    /// Tear the session down.  Safe to call when not connected.
    virtual void disconnect() = 0;

    /// True only when a real session is established.
    virtual bool isConnected() const = 0;

    /// Publish a tag value through the adapter boundary.
    virtual CommandResult publish(const PublishCommand &command) = 0;

    /// Register projections.  Each may be called once before `connect`.
    virtual void setTagSink(TagSink sink) = 0;
    virtual void setSourceSink(SourceSink sink) = 0;
    virtual void setStateSink(StateSink sink) = 0;
};

}  // namespace huayan::runtime::messaging
