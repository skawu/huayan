#include "HyEmbeddedBus.h"

#include <algorithm>
#include <unordered_set>

namespace Huayan::Messaging {

// ── TopicMatcher ─────────────────────────────────────────────────

std::vector<std::string> TopicMatcher::splitLevels(const std::string& path)
{
    std::vector<std::string> levels;
    size_t start = 0;
    while (true) {
        size_t pos = path.find('/', start);
        if (pos == std::string::npos) {
            levels.push_back(path.substr(start));
            break;
        }
        levels.push_back(path.substr(start, pos - start));
        start = pos + 1;
    }
    return levels;
}

bool TopicMatcher::matches(const std::string& pattern, const std::string& topic)
{
    if (pattern == "#") {
        return true;
    }

    const auto patLevels = splitLevels(pattern);
    const auto topLevels = splitLevels(topic);

    size_t pi = 0;
    size_t ti = 0;

    while (pi < patLevels.size() && ti < topLevels.size()) {
        const auto& p = patLevels[pi];
        const auto& t = topLevels[ti];

        if (p == "#") {
            // Multi-level wildcard matches all remaining topic levels
            return true;
        }
        if (p == "+") {
            // Single-level wildcard matches exactly one level
            ++pi;
            ++ti;
            continue;
        }
        if (p != t) {
            return false;
        }
        ++pi;
        ++ti;
    }

    // Both must be exhausted for an exact match
    // (unless pattern ends with # which already returned true)
    if (pi == patLevels.size() && ti == topLevels.size()) {
        return true;
    }

    // Pattern exhausted but topic has extra levels → no match
    if (pi == patLevels.size()) {
        return false;
    }

    // Pattern has remaining levels but topic is exhausted:
    // remaining pattern levels must all be "#" (# matches zero levels)
    while (pi < patLevels.size() && patLevels[pi] == "#") {
        ++pi;
    }
    return pi == patLevels.size();
}

// ── HyEmbeddedBus ────────────────────────────────────────────────

void HyEmbeddedBus::addListener(HyBusListener* listener)
{
    if (listener) {
        m_listeners.push_back(listener);
    }
}

void HyEmbeddedBus::subscribe(const std::string& pattern, HyBusListener* listener)
{
    if (listener) {
        m_subscriptions.emplace(pattern, listener);
    }
}

void HyEmbeddedBus::unsubscribe(const std::string& pattern, HyBusListener* listener)
{
    if (!listener) {
        return;
    }
    auto [begin, end] = m_subscriptions.equal_range(pattern);
    for (auto it = begin; it != end;) {
        if (it->second == listener) {
            it = m_subscriptions.erase(it);
        } else {
            ++it;
        }
    }
}

void HyEmbeddedBus::publish(const HyBusMessage& message) const
{
    // 1. Broadcast listeners receive ALL messages (unchanged behavior)
    for (auto* listener : m_listeners) {
        if (listener) {
            listener->onBusMessage(message);
        }
    }

    // 2. Subscribed listeners receive only matching topic messages.
    //    Deduplicate: skip any listener that already received via broadcast.
    const std::unordered_set<HyBusListener*> broadcastSet(m_listeners.begin(),
                                                           m_listeners.end());

    for (const auto& [pattern, listener] : m_subscriptions) {
        if (!listener) {
            continue;
        }
        // Skip if this listener already got the message via broadcast path
        if (broadcastSet.count(listener)) {
            continue;
        }
        if (TopicMatcher::matches(pattern, message.topic)) {
            listener->onBusMessage(message);
        }
    }
}

} // namespace Huayan::Messaging
