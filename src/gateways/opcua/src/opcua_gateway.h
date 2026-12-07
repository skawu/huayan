#pragma once
/// Huayan V0.4.1.0 — OPC UA Gateway.
///
/// A C++20 executable that bridges OPC UA servers to MQTT Sparkplug B.
///
/// Lifecycle:
///   1. Startup: connect to OPC UA server endpoint
///   2. Browse: recursively browse the namespace up to configured depth
///   3. Subscribe: create subscription + monitored items for data change
///   4. Birth: publish Sparkplug B NBIRTH with namespace metadata
///   5. Run: wait for data change notifications, publish each as NDATA
///   6. Shutdown: publish NDEATH, delete subscription, disconnect
///
/// CLI args:
///   --broker <uri>             MQTT broker URI (default: tcp://localhost:1883)
///   --endpoint <opc.tcp://>    OPC UA server endpoint (default: opc.tcp://localhost:4840)
///   --browse-depth <n>         Max namespace browse depth (default: 3)
///   --subscribe-count <n>      Max monitored items (default: 50)
///   --group <group_id>         Sparkplug group ID (default: opcua-group)
///   --node <edge_node_id>      Sparkplug edge node ID (default: opcua-gw-01)

#include <atomic>
#include <functional>
#include <memory>
#include <string>

// Forward declarations (same pattern as Modbus gateway's MqttForwarder)
namespace mqtt {
    class async_client;
    class callback;
    class connect_options;
}

namespace huayan {
namespace opcua_gateway {

/// Describes a node discovered during namespace browse.
struct OpcuaNode {
    int nsIndex = 0;           // Namespace index
    std::string nodeId;        // Node ID string
    // Parsed node identifier (kept as plain std types so this header does not
    // depend on open62541). Used to subscribe to the REAL browsed node.
    unsigned numericId = 0;       // numeric identifier when hasNumericId
    bool hasNumericId = false;    // numericId is meaningful only when true
    std::string stringId;         // string identifier when !hasNumericId
    std::string browseName;    // Human-readable name
    std::string displayName;   // Localized display name
    std::string nodeClass;     // "Object", "Variable", "Method", etc.
    std::string dataType;      // For Variable nodes: data type name
    int depth = 0;             // Browse depth from root
};

/// MQTT broker configuration.
/// #2751（D43）：网关侧同名型改名消歧 —— 与 `src/common/core/services/iprotocoladapter.h`
/// 的 Qt 侧 `MqttConfig` 不再同名（保留原字段与语义）。
struct OpcuaMqttConfig {
    std::string brokerUri;
    std::string groupId;
    std::string edgeNodeId;
};

/// Callback type for MQTT message arrivals.
using MqttMessageCallback = std::function<void(const std::string& topic,
                                                const std::string& payload)>;

/// MQTT Forwarder: wraps paho-mqtt-cpp async_client.
///
/// Identical to the one in modbus_gateway.h — duplicated for
/// gateway independence (no shared library dependency).
class MqttForwarder {
public:
    MqttForwarder(const std::string& brokerUri, const std::string& clientId);
    ~MqttForwarder();

    MqttForwarder(const MqttForwarder&) = delete;
    MqttForwarder& operator=(const MqttForwarder&) = delete;

    bool connect();
    void disconnect();
    bool isConnected() const;
    void setWill(const std::string& willTopic,
                 const std::string& willPayload,
                 int willQos = 1);
    void publish(const std::string& topic, const std::string& payload);
    void subscribe(const std::string& topicFilter, int qos = 1);
    void setMessageCallback(MqttMessageCallback cb);

    // Health subscription topics
    void setHealthTopics(const std::string& subscribeTopic, const std::string& responseTopic);
    std::string m_healthSubscribeTopic;
    std::string m_healthResponseTopic;

    // Internal callbacks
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

    bool m_hasWill = false;
    std::string m_willTopic;
    std::string m_willPayload;
    int m_willQos = 1;

    static constexpr int BASE_RECONNECT_DELAY_SEC = 1;
    static constexpr int MAX_RECONNECT_DELAY_SEC = 60;
    int m_reconnectDelaySec = BASE_RECONNECT_DELAY_SEC;
};

} // namespace opcua_gateway
} // namespace huayan
