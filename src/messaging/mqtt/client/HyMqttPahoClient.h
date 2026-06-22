#pragma once

#include "HyMqttClient.h"

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>

namespace Huayan::Messaging {

class HyEmbeddedBus;

/// Paho MQTT C++ implementation of HyMqttClient.
///
/// Wraps mqtt::async_client to provide connect / disconnect / publish /
/// subscribe with automatic reconnect using exponential backoff.
///
/// When HUAYAN_MQTT_BRIDGE_TO_EMBEDDEDBUS is defined and a HyEmbeddedBus
/// pointer is provided via setEmbeddedBus(), every incoming MQTT message
/// is also published to the embedded bus on the same topic.
class HyMqttPahoClient : public HyMqttClient {
public:
    HyMqttPahoClient();
    ~HyMqttPahoClient() override;

    // Non-copyable, non-movable
    HyMqttPahoClient(const HyMqttPahoClient&) = delete;
    HyMqttPahoClient& operator=(const HyMqttPahoClient&) = delete;
    HyMqttPahoClient(HyMqttPahoClient&&) = delete;
    HyMqttPahoClient& operator=(HyMqttPahoClient&&) = delete;

    // ── HyMqttClient interface ──────────────────────────────

    void connect(const std::string& brokerUri,
                 const std::string& clientId) override;

    void disconnect() override;

    bool isConnected() const override;

    void publish(const std::string& topic,
                 const std::vector<uint8_t>& payload,
                 HyMqttQoS qos = HyMqttQoS::AtLeastOnce) override;

    void subscribe(const std::string& topic,
                   HyMqttMessageCallback callback) override;

    void setCallbacks(HyMqttConnectionCallback onConnected,
                      HyMqttConnectionLostCallback onConnectionLost,
                      HyMqttMessageCallback onMessage) override;

    // ── Embedded-bus bridge ─────────────────────────────────

    /// Provide a pointer to the embedded bus for MQTT→bus bridging.
    /// The pointer must outlive this client.
    /// @note This is optional; if nullptr, bridging is skipped.
    void setEmbeddedBus(HyEmbeddedBus* bus);

private:
    // Forward-declared PIMPL type.
    struct Impl;
    std::unique_ptr<Impl> m_impl;

    // Callbacks
    HyMqttConnectionCallback       m_onConnected;
    HyMqttConnectionLostCallback   m_onConnectionLost;
    HyMqttMessageCallback          m_onMessage;

    // Embedded-bus bridge (optional, may be null)
    HyEmbeddedBus* m_embeddedBus = nullptr;

    // Per-topic subscription callbacks (overflow from global callback)
    std::mutex m_subMutex;
    std::unordered_map<std::string, HyMqttMessageCallback> m_subCallbacks;

    // Connection state
    std::atomic<bool> m_connected{false};

    // Reconnect backoff state
    std::mutex m_reconnectMutex;
    int m_reconnectAttempt = 0;
    static constexpr int kMaxReconnectDelaySec = 60;
};

} // namespace Huayan::Messaging
