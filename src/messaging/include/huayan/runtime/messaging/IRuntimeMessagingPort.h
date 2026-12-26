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
/// `Unknown` is distinct from `Disconnected`: it means no health assertion was
/// received, so the adapter must not claim a state it did not observe (R2-5).
enum class ConnectionState {
    Unknown, Disconnected, Connecting, Connected, Error
};

/// Data quality as observed on the wire (OPC UA / Sparkplug B convention).
enum class TagQuality { Good = 0, Bad = 1, Uncertain = 2 };

/// A single tag data point projected from the adapter boundary.
struct TagUpdate {
    std::string  tagPath;
    double       value{0.0};
    /// 0=Good, 1=Bad, 2=Uncertain (see TagQuality).  Defaults to Bad so an
    /// unparsed payload can never masquerade as a good reading.
    int          quality{static_cast<int>(TagQuality::Bad)};
    std::int64_t timestamp{0};
    /// Transport replay metadata: retained MQTT delivery is not a newly
    /// observed live sample. Defaults preserve other port implementations.
    bool retainedReplay{false};
    /// False if the transport rejected the wire value and supplied its
    /// established Bad-quality compatibility projection instead.
    bool validPayload{true};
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

/// A control write-back request (e.g. operator action).  The Runtime supplies
/// only controlled fields; topic construction/serialization/acknowledgement are
/// the adapter boundary's transport authority (#1187 frozen requirements 4/5).
///
/// #1187 frozen requirement 5: there is deliberately NO Runtime-produced
/// `payloadJson`.  Producing a body means deciding the wire representation, and
/// that decision belongs to the adapter boundary alone; the Runtime therefore
/// hands over typed semantic parameters and never a pre-encoded document.
struct ActionCommand {
    std::string  actionId;
    std::string  actionType;   // "toggle" | "ramp" | "pulse" | "setpoint"
    std::string  area;
    std::string  device;
    std::string  tag;
    /// Typed, controlled parameters (semantic; never a serialized body).
    double       value{0.0};          // primary value / state / pulse value
    double       rampTarget{0.0};     // ramp: target value
    double       rampDuration{0.0};   // ramp: duration in seconds
    int          pulseDurationMs{0};  // pulse: duration in milliseconds
    std::string  source;              // "dashboard" | "alarm" | "operator"
    std::int64_t submittedAt{0};      // Runtime submission stamp (epoch seconds)
};

/// Explicit execution mode.  Mock is NEVER inferred from a missing transport or
/// an unavailable broker (#1187 frozen requirement 3): it must be selected.
enum class CommandMode { Real, Mock };

/// A command's acceptance identity.  `accepted` means only that the adapter
/// ACCEPTED the request for transmission — it is NOT a broker/application
/// acknowledgement (#1187 R2-3).  `correlationId` must be echoed by any
/// completion so a result can be bound to this exact submission.
struct CommandTicket {
    bool         accepted{false};
    std::string  correlationId;
    std::string  detail;
    std::int64_t generation{0};
};

/// Completion projected back through the controlled adapter path.  A result is
/// only honoured when BOTH the session generation and the correlation identity
/// match the submission, so a stale or externally injected `_sys/*` message
/// cannot complete a pending command (#1187 R2-3/R2-4).
struct ActionOutcome {
    std::string actionId;
    std::string correlationId;
    bool        success{false};
    std::string message;
    std::int64_t generation{0};
};

/// The Qt-free port the Runtime consumes.  The adapter boundary implements it.
class IRuntimeMessagingPort {
public:
    using TagSink    = std::function<void(const TagUpdate &)>;
    using SourceSink = std::function<void(const SourceUpdate &)>;
    using StateSink  = std::function<void(ConnectionState)>;
    using ActionOutcomeSink = std::function<void(const ActionOutcome &)>;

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

    // ── Control write-back port (#1187 frozen requirements 1/3/4/5) ──────

    /// Submit a control action.  Returns an explicit failure when no real
    /// session exists and the mode is `Real` (fail closed) — the caller must
    /// NOT record a successful history entry in that case.
    virtual CommandResult submitAction(const ActionCommand &command,
                                       CommandMode mode) = 0;

    /// Submit a control action and obtain its acceptance ticket.  `accepted`
    /// means the adapter admitted the request for transmission only; the
    /// business completion arrives asynchronously via `ActionOutcome` carrying
    /// the same `correlationId` (R2-3/R2-4).  Callers MUST NOT treat
    /// acceptance as completion.
    virtual CommandTicket submitActionTicket(const ActionCommand &command,
                                             CommandMode mode) = 0;

    /// True only when an explicit Mock adapter is selected.  Default
    /// construction must never silently turn mock on.
    virtual bool isMockSelected() const = 0;

    /// Session generation that submitted commands must be bound to.  Outcomes
    /// carrying a different generation are stale and must be ignored.
    virtual std::int64_t sessionGeneration() const = 0;

    /// Register the controlled completion projection.
    virtual void setActionOutcomeSink(ActionOutcomeSink sink) = 0;
};

}  // namespace huayan::runtime::messaging
