#pragma once
/// Huayan V0.4.0.0 — MQTT Forwarder.
///
/// Wraps paho-mqtt-cpp async client.
/// - Subscribes to inbound tag data on huayan/v1/tags/#
/// - Publishes outbound tag changes on huayan/v1/tags/{area}/{device}/{tag}
/// - Automatic reconnection with exponential backoff.
///
/// Note: paho-mqtt-cpp async client runs its own internal thread.
/// Callbacks are invoked from that thread; thread-safe queues should be
/// used to hand messages to the main event loop.

#include <atomic>
#include <functional>
#include <memory>
#include <string>

// Forward declarations — keep the header lightweight.
namespace mqtt {
    class async_client;
    class callback;
    class connect_options;
}

namespace huayan {
namespace realtime {

class Forwarder {
public:
    using MessageCallback = std::function<void(const std::string& topic,
                                                const std::string& payload)>;
    using ConnectionCallback = std::function<void(bool connected)>;

    /// @param brokerUri  e.g. "tcp://localhost:1883"
    /// @param clientId   unique MQTT client ID
    Forwarder(const std::string& brokerUri, const std::string& clientId);
    ~Forwarder();

    Forwarder(const Forwarder&) = delete;
    Forwarder& operator=(const Forwarder&) = delete;

    // ── Connection ──────────────────────────────────────────────

    /// Initiate connection (blocking until complete or failed).
    bool connect();

    /// Disconnect gracefully.
    void disconnect();

    bool isConnected() const { return connected_.load(std::memory_order_acquire); }

    // ── Publish ─────────────────────────────────────────────────

    /// Publish a JSON payload to a specific tag topic.
    /// Topic: huayan/v1/tags/{area}/{device}/{tag}
    void publishTag(const std::string& area, const std::string& device,
                    const std::string& tag, const std::string& jsonPayload);

    // ── Subscriptions ──────────────────────────────────────────

    /// Subscribe to a topic filter (e.g. "huayan/v1/tags/#").
    void subscribe(const std::string& topicFilter, int qos = 1);

    // ── Callbacks ───────────────────────────────────────────────

    void setMessageCallback(MessageCallback cb);
    void setConnectionCallback(ConnectionCallback cb);

    // ── Internal (called by the callback adapter) ───────────────

    void onConnected();
    void onConnectionLost(const std::string& cause);
    void onMessageArrived(const std::string& topic, const std::string& payload);

private:
    // callback_ must be declared BEFORE client_ so it outlives it
    // (members destroyed in reverse declaration order).
    std::shared_ptr<mqtt::callback> callback_;
    std::unique_ptr<mqtt::async_client> client_;
    std::unique_ptr<mqtt::connect_options> connectOpts_;
    std::string brokerUri_;
    std::string clientId_;
    std::atomic<bool> connected_{false};

    MessageCallback messageCallback_;
    ConnectionCallback connectionCallback_;

    // Exponential backoff state.
    static constexpr int BASE_RECONNECT_DELAY_SEC = 1;
    static constexpr int MAX_RECONNECT_DELAY_SEC = 60;
    int reconnectDelaySec_ = BASE_RECONNECT_DELAY_SEC;
};

} // namespace realtime
} // namespace huayan
