#pragma once
/// Huayan V0.5.0.0 — MQTT Service Discovery.
///
/// Publishes periodic heartbeat on `_sys/discovery/{service_name}`
/// and responds to health check requests on `_sys/health/{service_name}`.
///
/// Heartbeat payload: {"name":"...","version":"...","status":"...","timestamp":N,"health_endpoint":"_sys/health/..."}
/// Health response:   {"status":"ok|degraded|down","uptime":N,"version":"..."}
///
/// Reconnects to MQTT broker on startup with configurable retry.

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <string>

// Forward declarations
namespace mqtt {
    class async_client;
    class callback;
    class connect_options;
}

namespace huayan {
namespace realtime {

enum class ServiceStatus {
    Ok,
    Degraded,
    Down
};

class DiscoveryService {
public:
    /// @param brokerUri   MQTT broker URI e.g. "tcp://localhost:1883"
    /// @param clientId    Unique MQTT client ID
    /// @param serviceName Service identifier (e.g. "huayan-realtime")
    /// @param version     Semantic version string (e.g. "0.5.0.0")
    DiscoveryService(const std::string& brokerUri,
                     const std::string& clientId,
                     const std::string& serviceName,
                     const std::string& version);
    ~DiscoveryService();

    DiscoveryService(const DiscoveryService&) = delete;
    DiscoveryService& operator=(const DiscoveryService&) = delete;

    // ── Lifecycle ──────────────────────────────────────────────

    /// Connect to MQTT broker with retry. Blocks until connected or
    /// retries exhausted.
    /// @param maxRetries   Max connection attempts (0 = infinite)
    /// @param retryDelayMs Delay between retries in ms
    /// @return true if connected
    bool connect(int maxRetries = 0, int retryDelayMs = 3000);

    /// Disconnect gracefully.
    void disconnect();

    bool isConnected() const { return connected_.load(std::memory_order_acquire); }

    // ── Heartbeat ──────────────────────────────────────────────

    /// Publish a single heartbeat immediately.
    void publishHeartbeat();

    /// Get the heartbeat topic string.
    std::string heartbeatTopic() const;

    // ── Health ─────────────────────────────────────────────────

    /// Set a custom health check callback. Called when a health
    /// request arrives. Should return JSON health payload.
    using HealthCallback = std::function<std::string()>;
    void setHealthCallback(HealthCallback cb);

    /// Get the health check topic string.
    std::string healthTopic() const;

    // ── Status ─────────────────────────────────────────────────

    void setStatus(ServiceStatus status);
    ServiceStatus status() const { return status_.load(std::memory_order_acquire); }

    // ── Uptime ─────────────────────────────────────────────────

    /// Seconds since connect() was called.
    long uptimeSec() const;

    // ── Internal callbacks (called by the MQTT callback adapter) ─

    void onConnected();
    void onConnectionLost(const std::string& cause);
    void onMessageArrived(const std::string& topic, const std::string& payload);

private:
    std::string buildHeartbeatPayload() const;
    std::string buildHealthResponse() const;

    // Order matters: callback_ must outlive client_
    std::shared_ptr<mqtt::callback> callback_;
    std::unique_ptr<mqtt::async_client> client_;
    std::unique_ptr<mqtt::connect_options> connectOpts_;

    std::string brokerUri_;
    std::string clientId_;
    std::string serviceName_;
    std::string version_;
    std::string heartbeatTopic_;
    std::string healthTopic_;

    std::atomic<bool> connected_{false};
    std::atomic<ServiceStatus> status_{ServiceStatus::Ok};
    std::chrono::steady_clock::time_point startTime_;

    HealthCallback healthCallback_;
};

} // namespace realtime
} // namespace huayan
