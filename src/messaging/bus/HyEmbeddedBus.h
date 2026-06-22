#pragma once

#include "HyBusMessage.h"

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Huayan::Messaging {

class HyBusListener {
public:
    virtual ~HyBusListener() = default;
    virtual void onBusMessage(const HyBusMessage& message) = 0;
};

/// @brief MQTT-style wildcard topic matcher.
///
/// Supports:
///   +  — matches exactly one level between separators
///   #  — matches zero or more remaining levels (must appear at end)
class TopicMatcher {
public:
    /// @brief Check if @p topic matches @p pattern using MQTT wildcards.
    static bool matches(const std::string& pattern, const std::string& topic);

    /// @brief Split a topic/pattern string into level tokens by '/'.
    static std::vector<std::string> splitLevels(const std::string& path);
};

class HyEmbeddedBus {
public:
    /// @brief Register a broadcast listener — receives ALL messages (unchanged).
    void addListener(HyBusListener* listener);

    /// @brief Subscribe a listener to a specific topic pattern.
    ///        The listener will receive only messages whose topic matches @p pattern.
    ///        Wildcards: + (single level), # (multi level).
    /// @param pattern  Topic pattern (may contain + and #)
    /// @param listener Listener to notify on matching messages
    void subscribe(const std::string& pattern, HyBusListener* listener);

    /// @brief Unsubscribe a listener from a specific topic pattern.
    /// @param pattern  Previously subscribed topic pattern
    /// @param listener Listener to remove
    void unsubscribe(const std::string& pattern, HyBusListener* listener);

    /// @brief Publish a message.
    ///        Broadcast listeners (addListener) receive all messages.
    ///        Subscribed listeners receive only messages matching their pattern.
    void publish(const HyBusMessage& message) const;

private:
    std::vector<HyBusListener*> m_listeners;
    std::unordered_multimap<std::string, HyBusListener*> m_subscriptions;
};

} // namespace Huayan::Messaging
