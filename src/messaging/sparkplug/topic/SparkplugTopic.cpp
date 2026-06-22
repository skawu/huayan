#include "SparkplugTopic.h"

#include <sstream>
#include <vector>

namespace Huayan::Messaging::Sparkplug {

// ── Message type helpers ─────────────────────────────────────────

static constexpr const char* kNamespace = "spBv1.0";

const char* sparkplugMessageTypeToString(SparkplugMessageType type)
{
    switch (type) {
    case SparkplugMessageType::NBIRTH:  return "NBIRTH";
    case SparkplugMessageType::NDEATH:  return "NDEATH";
    case SparkplugMessageType::DBIRTH:  return "DBIRTH";
    case SparkplugMessageType::DDEATH:  return "DDEATH";
    case SparkplugMessageType::DDATA:   return "DDATA";
    case SparkplugMessageType::NDATA:   return "NDATA";
    case SparkplugMessageType::STATE:   return "STATE";
    case SparkplugMessageType::CMD:     return "CMD";
    default:                            return "UNKNOWN";
    }
}

SparkplugMessageType parseMessageType(const std::string& str)
{
    if (str == "NBIRTH")  return SparkplugMessageType::NBIRTH;
    if (str == "NDEATH")  return SparkplugMessageType::NDEATH;
    if (str == "DBIRTH")  return SparkplugMessageType::DBIRTH;
    if (str == "DDEATH")  return SparkplugMessageType::DDEATH;
    if (str == "DDATA")   return SparkplugMessageType::DDATA;
    if (str == "NDATA")   return SparkplugMessageType::NDATA;
    if (str == "STATE")   return SparkplugMessageType::STATE;
    if (str == "CMD")     return SparkplugMessageType::CMD;
    return SparkplugMessageType::UNKNOWN;
}

// ── SparkplugTopic ───────────────────────────────────────────────

static std::vector<std::string> splitTopic(const std::string& topic)
{
    std::vector<std::string> parts;
    std::istringstream stream(topic);
    std::string part;
    while (std::getline(stream, part, '/')) {
        parts.push_back(part);
    }
    return parts;
}

SparkplugTopic::SparkplugTopic(const std::string& topic)
{
    const auto parts = splitTopic(topic);

    // Minimum: spBv1.0/groupId/edgeId/deviceId/messageType  (5 segments)
    if (parts.size() < 5) {
        throw std::invalid_argument(
            "SparkplugTopic: invalid topic format — expected at least 5 segments, got " +
            std::to_string(parts.size()) + ": " + topic);
    }

    // Validate namespace
    if (parts[0] != kNamespace) {
        throw std::invalid_argument(
            "SparkplugTopic: invalid namespace '" + parts[0] +
            "', expected '" + kNamespace + "': " + topic);
    }

    m_namespace = parts[0];
    m_groupId   = parts[1];
    m_edgeId    = parts[2];
    m_deviceId  = parts[3];
    m_messageTypeStr = parts[4];
    m_messageType = parseMessageType(parts[4]);

    if (m_messageType == SparkplugMessageType::UNKNOWN) {
        throw std::invalid_argument(
            "SparkplugTopic: unsupported message type '" + m_messageTypeStr + "': " + topic);
    }

    // Optional 6th segment: metric name (DDATA/NDATA/CMD only)
    if (parts.size() >= 6) {
        if (m_messageType == SparkplugMessageType::DDATA ||
            m_messageType == SparkplugMessageType::NDATA ||
            m_messageType == SparkplugMessageType::CMD) {
            // Join remaining parts as the metric name (metric names may contain '/')
            std::string metric;
            for (size_t i = 5; i < parts.size(); ++i) {
                if (i > 5) metric += '/';
                metric += parts[i];
            }
            m_metricName = metric;
        } else {
            throw std::invalid_argument(
                "SparkplugTopic: metric name not allowed for message type '" +
                m_messageTypeStr + "': " + topic);
        }
    }

    m_valid = true;
}

std::string SparkplugTopic::toTopicString() const
{
    std::string result;
    result += m_namespace;
    result += '/';
    result += m_groupId;
    result += '/';
    result += m_edgeId;
    result += '/';
    result += m_deviceId;
    result += '/';
    result += m_messageTypeStr;
    return result;
}

} // namespace Huayan::Messaging::Sparkplug
