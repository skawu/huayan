#pragma once
/// Huayan V0.4.1.0 — Modbus TCP Gateway.
///
/// A C++20 executable that bridges Modbus TCP slaves to MQTT Sparkplug B.
///
/// Lifecycle:
///   1. Startup: connect to Modbus TCP slave, scan register range
///   2. Birth: publish Sparkplug B NBIRTH + DBIRTH with device metadata
///   3. Run: poll holding/input registers at configured rate,
///           publish each value as NDATA/DDATA metrics
///   4. Shutdown: publish NDEATH + DDEATH, disconnect gracefully
///
/// CLI args:
///   --broker <host:port>       MQTT broker URI (default: tcp://localhost:1883)
///   --device <ip:port>         Modbus TCP slave address (default: 127.0.0.1:502)
///   --scan-range <start-end>   Register scan range (default: 0-100)
///   --rate <hz>                Poll rate in Hz (default: 10)
///   --group <group_id>         Sparkplug group ID (default: "modbus-group")
///   --node <edge_node_id>      Sparkplug edge node ID (default: "modbus-gw-01")

#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <vector>

// Forward declarations
namespace mqtt {
    class async_client;
    class callback;
    class connect_options;
}

namespace huayan {
namespace modbus_gateway {

/// A single Modbus register — either holding or input register.
struct ModbusRegister {
    int address = 0;         // Register address (0-based offset)
    bool isInput = false;    // true = input register, false = holding register
    int slaveId = 1;         // Modbus slave ID (default 1)
    std::string name;        // Sparkplug metric name (e.g. "HR_0", "IR_100")
    uint16_t value = 0;      // Last read value
    bool valid = false;      // Whether a successful read has occurred
};

/// ModbusTCPDevice configuration and state.
struct ModbusDeviceConfig {
    std::string ip;
    int port = 502;
    int scanStart = 0;
    int scanEnd = 100;
    double rateHz = 10.0;
};

/// MQTT broker configuration.
/// #2751（D43）：网关侧同名型改名消歧 —— 与 `src/common/core/services/iprotocoladapter.h`
/// 的 Qt 侧 `MqttConfig` 不再同名（保留原字段与语义）。
struct ModbusMqttConfig {
    std::string brokerUri;
    std::string groupId;
    std::string edgeNodeId;
};

/// Callback type for MQTT message arrivals (topic → payload).
using MqttMessageCallback = std::function<void(const std::string& topic,
                                                const std::string& payload)>;

/// Forwarder: wraps paho-mqtt-cpp async_client with auto-reconnect.
///
/// Reuses the same pattern as services/realtime/src/Forwarder but
/// adapted for Sparkplug B topic publishing.
class MqttForwarder {
public:
    MqttForwarder(const std::string& brokerUri, const std::string& clientId);
    ~MqttForwarder();

    MqttForwarder(const MqttForwarder&) = delete;
    MqttForwarder& operator=(const MqttForwarder&) = delete;

    /// Set the MQTT Last Will Testament before calling connect().
    /// Must be called before connect().
    void setWill(const std::string& willTopic,
                 const std::string& willPayload,
                 int willQos = 1);

    bool connect();
    void disconnect();
    bool isConnected() const;

    /// Publish a payload to a Sparkplug B topic with QoS 1.
    void publish(const std::string& topic, const std::string& payload);

    /// Subscribe to a topic filter.
    void subscribe(const std::string& topicFilter, int qos = 1);

    void setMessageCallback(MqttMessageCallback cb);

    // Health subscription topics
    void setHealthTopics(const std::string& subscribeTopic, const std::string& responseTopic);
    std::string m_healthSubscribeTopic;
    std::string m_healthResponseTopic;

    // Internal (called by callback adapter)
    void onConnected();
    void onConnectionLost(const std::string& cause);
    void onMessageArrived(const std::string& topic, const std::string& payload);

private:
    std::shared_ptr<mqtt::callback> m_callback;
    std::unique_ptr<mqtt::async_client> m_client;
    std::shared_ptr<mqtt::connect_options> m_connectOpts;
    std::string m_brokerUri;
    std::string m_clientId;
    std::atomic<bool> connected_{false};
    MqttMessageCallback m_messageCallback;

    // Last Will Testament state (pre-set before connect).
    bool m_hasWill = false;
    std::string m_willTopic;
    std::string m_willPayload;
    int m_willQos = 1;

    // Health subscription
    std::string m_healthSubscribeTopic;
    std::string m_healthResponseTopic;

    static constexpr int BASE_RECONNECT_DELAY_SEC = 1;
    static constexpr int MAX_RECONNECT_DELAY_SEC = 60;
    int m_reconnectDelaySec = BASE_RECONNECT_DELAY_SEC;
};

} // namespace modbus_gateway
} // namespace huayan
