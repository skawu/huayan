#pragma once
/// Huayan V0.4.1.0 — Sparkplug B Communication Contract.
///
/// Defines the Sparkplug B topic format, metric data structures,
/// and NBIRTH/NDATA/DBIRTH/DDATA/NDEATH/DDEATH payload template functions
/// for the Modbus TCP and OPC UA gateways.
///
/// Sparkplug B Specification (spBv1.0) topic format:
///   spBv1.0/{group_id}/{message_type}/{edge_node_id}[/{device_id}]
///
/// Message types:
///   NBIRTH  — Edge Node Birth: published on startup with node metadata
///   NDEATH  — Edge Node Death: published on shutdown (will message)
///   DBIRTH  — Device Birth: published on device discovery
///   DDEATH  — Device Death: published on device removal
///   NDATA   — Edge Node Data: periodic/report-by-exception data from node
///   DDATA   — Device Data: periodic/report-by-exception data from device
///
/// bdSeq: monotonically increasing sequence number for birth/death sequencing.
///   Reset to 0 on restart. Incremented with each NBIRTH/DBIRTH/NDEATH/DDEATH.
///
/// Payload format: JSON (per Sparkplug B spec, Google Protocol Buffers is
/// the canonical wire format; this implementation uses JSON for simplicity
/// and debuggability, with Protobuf support deferred to V0.6.0.0).

#include <atomic>
#include <chrono>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace huayan {
namespace sparkplug {

// ── Message type constants ──────────────────────────────────────

/// Sparkplug B message type identifiers used in MQTT topics.
enum class MessageType {
    NBIRTH,   // Edge Node Birth Certificate
    NDEATH,   // Edge Node Death Certificate (LWT)
    DBIRTH,   // Device Birth Certificate
    DDEATH,   // Device Death Certificate
    NDATA,    // Edge Node Data
    DDATA,    // Device Data
    NCMD,     // Edge Node Command (future)
    DCMD,     // Device Command (future)
    STATE,    // Primary Host state (future)
};

/// Convert MessageType to its Sparkplug topic string.
inline const char* messageTypeToString(MessageType mt)
{
    switch (mt) {
        case MessageType::NBIRTH: return "NBIRTH";
        case MessageType::NDEATH: return "NDEATH";
        case MessageType::DBIRTH: return "DBIRTH";
        case MessageType::DDEATH: return "DDEATH";
        case MessageType::NDATA:  return "NDATA";
        case MessageType::DDATA:  return "DDATA";
        case MessageType::NCMD:   return "NCMD";
        case MessageType::DCMD:   return "DCMD";
        case MessageType::STATE:  return "STATE";
        default:                  return "UNKNOWN";
    }
}

// ── Metric data types ────────────────────────────────────────────

/// Sparkplug metric data types.
enum class MetricDataType : uint8_t {
    Unknown  = 0,
    Int8     = 1,
    UInt8    = 2,
    Int16    = 3,
    UInt16   = 4,
    Int32    = 5,
    UInt32   = 6,
    Int64    = 7,
    UInt64   = 8,
    Float    = 9,
    Double   = 10,
    Boolean  = 11,
    String   = 12,
    DateTime = 13,
    Text     = 14,
    UUID     = 15,
    DataSet  = 16,
    Bytes    = 17,
    File     = 18,
    Template = 19,
};

inline const char* metricTypeToString(MetricDataType mt)
{
    switch (mt) {
        case MetricDataType::Int8:     return "Int8";
        case MetricDataType::UInt8:    return "UInt8";
        case MetricDataType::Int16:    return "Int16";
        case MetricDataType::UInt16:   return "UInt16";
        case MetricDataType::Int32:    return "Int32";
        case MetricDataType::UInt32:   return "UInt32";
        case MetricDataType::Int64:    return "Int64";
        case MetricDataType::UInt64:   return "UInt64";
        case MetricDataType::Float:    return "Float";
        case MetricDataType::Double:   return "Double";
        case MetricDataType::Boolean:  return "Boolean";
        case MetricDataType::String:   return "String";
        case MetricDataType::DateTime: return "DateTime";
        case MetricDataType::Text:     return "Text";
        case MetricDataType::UUID:     return "UUID";
        default:                       return "Unknown";
    }
}

// ── Metric structure ─────────────────────────────────────────────

/// A single Sparkplug metric — the atomic unit of data in a payload.
struct Metric {
    std::string name;           // Unique metric name within the payload
    MetricDataType dataType = MetricDataType::Unknown;
    bool isHistorical = false;  // Set for backfill/replay data
    bool isTransient = false;   // Set for transient (non-persisted) data
    bool isNull = false;        // Set if the value is null/invalid
    std::string value;          // JSON-encoded value (number, string, bool, etc.)

    /// Convenience: set a double value.
    static Metric makeDouble(const std::string& name, double v)
    {
        return {name, MetricDataType::Double, false, false, false, std::to_string(v)};
    }

    /// Convenience: set an int64 value.
    static Metric makeInt64(const std::string& name, int64_t v)
    {
        return {name, MetricDataType::Int64, false, false, false, std::to_string(v)};
    }

    /// Convenience: set a string value.
    static Metric makeString(const std::string& name, const std::string& v)
    {
        // JSON-encode the string value: wrap in quotes and escape special chars.
        std::string escaped;
        escaped.reserve(v.size() + 2);
        escaped += '"';
        for (char c : v) {
            if (c == '"')  escaped += "\\\"";
            else if (c == '\\') escaped += "\\\\";
            else if (c == '\n') escaped += "\\n";
            else escaped += c;
        }
        escaped += '"';
        return {name, MetricDataType::String, false, false, false, escaped};
    }

    /// Convenience: set a boolean value.
    static Metric makeBool(const std::string& name, bool v)
    {
        return {name, MetricDataType::Boolean, false, false, false, v ? "true" : "false"};
    }
};

// ── Topic builder ────────────────────────────────────────────────

/// Build a Sparkplug B MQTT topic string.
///
/// Format: spBv1.0/{group_id}/{message_type}/{edge_node_id}[/{device_id}]
///
/// @param groupId       Sparkplug group identifier (logical grouping)
/// @param mt            Message type (NBIRTH, NDATA, etc.)
/// @param edgeNodeId    Edge node identifier (unique within group)
/// @param deviceId      Optional device ID (for DBIRTH, DDATA, DDEATH, DCMD)
inline std::string buildTopic(const std::string& groupId,
                               MessageType mt,
                               const std::string& edgeNodeId,
                               const std::string& deviceId = "")
{
    std::ostringstream oss;
    oss << "spBv1.0/" << groupId << "/"
        << messageTypeToString(mt) << "/"
        << edgeNodeId;
    if (!deviceId.empty()) {
        oss << "/" << deviceId;
    }
    return oss.str();
}

// ── Birth/Death sequence number ──────────────────────────────────

/// Atomic sequence number for birth/death message ordering.
/// Reset to 0 on process restart.
class SeqManager {
public:
    SeqManager() : seq_(0) {}

    /// Get the current sequence number.
    uint64_t current() const { return seq_.load(std::memory_order_acquire); }

    /// Increment and return the new sequence number.
    uint64_t next() { return seq_.fetch_add(1, std::memory_order_acq_rel) + 1; }

    /// Reset sequence to 0 (called on restart).
    void reset() { seq_.store(0, std::memory_order_release); }

private:
    std::atomic<uint64_t> seq_{0};
};

// ── Payload builders (JSON serialization) ────────────────────────

/// Encode a single Metric as a JSON object fragment.
/// Example: {"name":"temp","timestamp":1720000000000,"dataType":"Double","value":42.5}
inline std::string metricToJson(const Metric& m, int64_t timestamp)
{
    std::ostringstream json;
    json << "{";
    json << "\"name\":\"" << m.name << "\",";
    json << "\"timestamp\":" << timestamp << ",";
    json << "\"dataType\":\"" << metricTypeToString(m.dataType) << "\",";
    if (m.isHistorical) json << "\"isHistorical\":true,";
    if (m.isTransient)  json << "\"isTransient\":true,";
    if (m.isNull) {
        json << "\"isNull\":true";
        // Sparkplug B requires a default value even for null metrics.
        // For numeric types, emit 0; for others, emit empty string.
        switch (m.dataType) {
            case MetricDataType::String:
            case MetricDataType::Text:
            case MetricDataType::UUID:
                json << ",\"value\":\"\"";
                break;
            default:
                json << ",\"value\":0";
                break;
        }
    } else {
        json << "\"value\":" << m.value;
    }
    json << "}";
    return json.str();
}

/// Build a metrics JSON array from a vector of metrics.
/// Example: [{"name":"temp",...},{"name":"pressure",...}]
inline std::string metricsArrayToJson(const std::vector<Metric>& metrics, int64_t timestamp)
{
    std::ostringstream json;
    json << "[";
    for (size_t i = 0; i < metrics.size(); ++i) {
        if (i > 0) json << ",";
        json << metricToJson(metrics[i], timestamp);
    }
    json << "]";
    return json.str();
}

/// Build a complete NBIRTH payload.
///
/// NBIRTH (Node Birth Certificate) is published once on startup.
/// It contains:
///   - timestamp: current time in milliseconds since epoch
///   - seq: monotonically increasing birth sequence number
///   - metrics: array of node-level metadata (scan range, rate, etc.)
///   - bdSeq: birth/death sequence from SeqManager
inline std::string buildNBirth(const std::string& edgeNodeId,
                                const std::string& groupId,
                                uint64_t bdSeq,
                                const std::vector<Metric>& nodeMetrics)
{
    int64_t ts = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    std::ostringstream json;
    json << "{";
    json << "\"timestamp\":" << ts << ",";
    json << "\"seq\":" << bdSeq << ",";
    json << "\"bdSeq\":" << bdSeq << ",";
    json << "\"uuid\":\"" << groupId << "-" << edgeNodeId << "\",";
    json << "\"metrics\":" << metricsArrayToJson(nodeMetrics, ts);
    json << "}";
    return json.str();
}

/// Build a complete NDEATH payload.
///
/// NDEATH (Node Death Certificate) is published as the MQTT LWT (Last Will
/// Testament) and on graceful shutdown. It signals that the edge node is
/// no longer online.
inline std::string buildNDeath(const std::string& edgeNodeId,
                                const std::string& groupId,
                                uint64_t bdSeq)
{
    int64_t ts = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    std::ostringstream json;
    json << "{";
    json << "\"timestamp\":" << ts << ",";
    json << "\"seq\":" << bdSeq << ",";
    json << "\"bdSeq\":" << bdSeq << ",";
    json << "\"uuid\":\"" << groupId << "-" << edgeNodeId << "\",";
    // NDEATH may optionally carry final metrics; empty array per spec.
    json << "\"metrics\":[]";
    json << "}";
    return json.str();
}

/// Build a complete DBIRTH payload.
///
/// DBIRTH (Device Birth Certificate) is published when a device is first
/// discovered. It contains the device's metric definitions.
inline std::string buildDBirth(const std::string& edgeNodeId,
                                const std::string& groupId,
                                const std::string& deviceId,
                                uint64_t bdSeq,
                                const std::vector<Metric>& deviceMetrics)
{
    int64_t ts = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    std::ostringstream json;
    json << "{";
    json << "\"timestamp\":" << ts << ",";
    json << "\"seq\":" << bdSeq << ",";
    json << "\"bdSeq\":" << bdSeq << ",";
    json << "\"uuid\":\"" << groupId << "-" << edgeNodeId << "-" << deviceId << "\",";
    json << "\"metrics\":" << metricsArrayToJson(deviceMetrics, ts);
    json << "}";
    return json.str();
}

/// Build a complete DDEATH payload.
///
/// DDEATH (Device Death Certificate) is published when a device is removed
/// or the gateway is shutting down.
inline std::string buildDDeath(const std::string& edgeNodeId,
                                const std::string& groupId,
                                const std::string& deviceId,
                                uint64_t bdSeq)
{
    int64_t ts = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    std::ostringstream json;
    json << "{";
    json << "\"timestamp\":" << ts << ",";
    json << "\"seq\":" << bdSeq << ",";
    json << "\"bdSeq\":" << bdSeq << ",";
    json << "\"uuid\":\"" << groupId << "-" << edgeNodeId << "-" << deviceId << "\",";
    json << "\"metrics\":[]";
    json << "}";
    return json.str();
}

/// Build a complete NDATA payload.
///
/// NDATA is published periodically (or on change) with current metric values
/// for the edge node.
inline std::string buildNData(const std::string& edgeNodeId,
                               const std::string& groupId,
                               uint64_t seq,
                               const std::vector<Metric>& metrics)
{
    int64_t ts = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    std::ostringstream json;
    json << "{";
    json << "\"timestamp\":" << ts << ",";
    json << "\"seq\":" << seq << ",";
    json << "\"uuid\":\"" << groupId << "-" << edgeNodeId << "\",";
    json << "\"metrics\":" << metricsArrayToJson(metrics, ts);
    json << "}";
    return json.str();
}

/// Build a complete DDATA payload.
///
/// DDATA is published periodically with current metric values for a device.
inline std::string buildDData(const std::string& edgeNodeId,
                               const std::string& groupId,
                               const std::string& deviceId,
                               uint64_t seq,
                               const std::vector<Metric>& metrics)
{
    int64_t ts = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    std::ostringstream json;
    json << "{";
    json << "\"timestamp\":" << ts << ",";
    json << "\"seq\":" << seq << ",";
    json << "\"uuid\":\"" << groupId << "-" << edgeNodeId << "-" << deviceId << "\",";
    json << "\"metrics\":" << metricsArrayToJson(metrics, ts);
    json << "}";
    return json.str();
}

// ── MQTT Last Will Testament builder ─────────────────────────────

/// Build the MQTT LWT topic and payload for NDEATH.
/// This should be set in mqtt::connect_options as the will message.
struct WillMessage {
    std::string topic;
    std::string payload;
};

inline WillMessage buildNodeWill(const std::string& groupId,
                                  const std::string& edgeNodeId,
                                  uint64_t bdSeq)
{
    WillMessage wm;
    wm.topic = buildTopic(groupId, MessageType::NDEATH, edgeNodeId);
    wm.payload = buildNDeath(edgeNodeId, groupId, bdSeq);
    return wm;
}

} // namespace sparkplug
} // namespace huayan
