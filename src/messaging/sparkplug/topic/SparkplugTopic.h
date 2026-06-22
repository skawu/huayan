#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace Huayan::Messaging::Sparkplug {

/// @brief Sparkplug B v1.0 message types.
enum class SparkplugMessageType {
    NBIRTH,
    NDEATH,
    DBIRTH,
    DDEATH,
    DDATA,
    NDATA,
    STATE,
    CMD,
    UNKNOWN
};

/// @brief Convert a SparkplugMessageType to its string representation.
const char* sparkplugMessageTypeToString(SparkplugMessageType type);

/// @brief Parse a string to a SparkplugMessageType.
SparkplugMessageType parseMessageType(const std::string& str);

/// @brief Structured representation of a parsed Sparkplug B v1.0 topic.
///
/// Format: spBv1.0/{groupId}/{edgeId}/{deviceId}/{messageType}[/{metricName}]
///
/// Examples:
///   spBv1.0/MyGroup/MyEdge/MyDevice/NBIRTH
///   spBv1.0/MyGroup/MyEdge/MyDevice/DDATA/Temperature
class SparkplugTopic {
public:
    /// @brief Parse a Sparkplug B v1.0 topic string.
    /// @throws std::invalid_argument if the topic format is invalid.
    explicit SparkplugTopic(const std::string& topic);

    /// @brief Default constructor for uninitialized topic.
    SparkplugTopic() = default;

    /// @brief Accessors
    const std::string& topicNamespace() const { return m_namespace; }
    const std::string& groupId() const { return m_groupId; }
    const std::string& edgeId() const { return m_edgeId; }
    const std::string& deviceId() const { return m_deviceId; }
    SparkplugMessageType messageType() const { return m_messageType; }
    const std::string& messageTypeStr() const { return m_messageTypeStr; }

    /// @brief Optional metric name (only for DDATA/NDATA/CMD with 6 segments).
    bool hasMetricName() const { return m_metricName.has_value(); }
    const std::string& metricName() const { return m_metricName.value(); }

    /// @brief Reconstruct the full topic string (without metric name).
    std::string toTopicString() const;

    /// @brief Check if the topic is valid (successfully parsed).
    bool isValid() const { return m_valid; }

private:
    bool m_valid = false;
    std::string m_namespace;
    std::string m_groupId;
    std::string m_edgeId;
    std::string m_deviceId;
    SparkplugMessageType m_messageType = SparkplugMessageType::UNKNOWN;
    std::string m_messageTypeStr;
    std::optional<std::string> m_metricName;
};

} // namespace Huayan::Messaging::Sparkplug
