#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace Huayan::Messaging {

/// QoS levels for MQTT message delivery.
enum class HyMqttQoS : int {
    AtMostOnce  = 0,
    AtLeastOnce = 1,
    ExactlyOnce = 2,
};

/// Callback invoked when a message is received.
/// @param topic   The MQTT topic on which the message arrived.
/// @param payload The raw message payload bytes.
using HyMqttMessageCallback =
    std::function<void(const std::string& topic, const std::vector<uint8_t>& payload)>;

/// Callback invoked when a connection is established or re-established.
using HyMqttConnectionCallback = std::function<void()>;

/// Callback invoked when the connection is lost.
/// @param cause A human-readable description of the failure cause.
using HyMqttConnectionLostCallback = std::function<void(const std::string& cause)>;

/// Abstract MQTT client interface.
///
/// Defines connect/disconnect/publish/subscribe operations with
/// configurable QoS and callback registration.  Concrete implementations
/// wrap a specific MQTT library (e.g. Paho).
class HyMqttClient {
public:
    virtual ~HyMqttClient() = default;

    /// Connect to an MQTT broker.
    /// @param brokerUri  Broker address (e.g. "tcp://localhost:1883").
    /// @param clientId   Unique client identifier.
    virtual void connect(const std::string& brokerUri, const std::string& clientId) = 0;

    /// Disconnect from the broker gracefully.
    virtual void disconnect() = 0;

    /// Returns true when a connection to the broker is established.
    virtual bool isConnected() const = 0;

    /// Publish a message to a topic.
    /// @param topic   The MQTT topic string.
    /// @param payload The raw bytes to publish.
    /// @param qos     Delivery quality of service (default: AtLeastOnce).
    virtual void publish(const std::string& topic,
                         const std::vector<uint8_t>& payload,
                         HyMqttQoS qos = HyMqttQoS::AtLeastOnce) = 0;

    /// Subscribe to a topic filter.
    /// @param topic    The MQTT topic filter (may contain wildcards).
    /// @param callback Invoked for every matching incoming message.
    virtual void subscribe(const std::string& topic, HyMqttMessageCallback callback) = 0;

    /// Register top-level lifecycle and message callbacks.
    /// @param onConnected      Invoked on (re-)connection success.
    /// @param onConnectionLost Invoked when the connection drops.
    /// @param onMessage        Invoked for every incoming message on subscribed topics.
    virtual void setCallbacks(HyMqttConnectionCallback onConnected,
                              HyMqttConnectionLostCallback onConnectionLost,
                              HyMqttMessageCallback onMessage) = 0;
};

} // namespace Huayan::Messaging
