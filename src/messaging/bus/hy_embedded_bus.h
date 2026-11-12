#pragma once

#include "hy_bus_message.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace huayan::Messaging {

class HyBusListener {
public:
    virtual ~HyBusListener() = default;
    virtual void onBusMessage(const HyBusMessage& message) = 0;
};

/// @brief MQTT-style wildcard topic matcher.
///
/// Supports:
///   +  — matches exactly one level between separators
///   #  — matches zero or more remaining levels
class TopicMatcher {
public:
    /// @brief Check if @p topic matches @p pattern using MQTT-style wildcards.
    static bool matches(const std::string& pattern, const std::string& topic);

    /// @brief Split a topic or pattern string into level tokens by '/'.
    static std::vector<std::string> splitLevels(const std::string& path);
};

class HyEmbeddedBus {
public:
    /// @brief Register a broadcast listener that receives all messages.
    void addListener(HyBusListener* listener);

    /// @brief Subscribe a listener to a topic pattern.
    ///
    /// Wildcards:
    /// - + matches one topic level.
    /// - # matches zero or more remaining topic levels.
    void subscribe(const std::string& pattern, HyBusListener* listener);

    /// @brief Remove a listener from a topic pattern.
    void unsubscribe(const std::string& pattern, HyBusListener* listener);

    /// @brief Publish a message to broadcast listeners and matching subscribers.
    void publish(const HyBusMessage& message) const;

private:
    std::vector<HyBusListener*> m_listeners;
    std::unordered_multimap<std::string, HyBusListener*> m_subscriptions;
};

} // namespace huayan::Messaging
