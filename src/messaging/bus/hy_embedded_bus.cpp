#include "hy_embedded_bus.h"

#include <unordered_set>

namespace huayan::Messaging {

std::vector<std::string> TopicMatcher::splitLevels(const std::string& path)
{
    std::vector<std::string> levels;
    std::size_t start = 0;

    while (true) {
        const std::size_t pos = path.find('/', start);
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

    const auto patternLevels = splitLevels(pattern);
    const auto topicLevels = splitLevels(topic);

    std::size_t patternIndex = 0;
    std::size_t topicIndex = 0;

    while (patternIndex < patternLevels.size() && topicIndex < topicLevels.size()) {
        const auto& patternLevel = patternLevels[patternIndex];
        const auto& topicLevel = topicLevels[topicIndex];

        if (patternLevel == "#") {
            return true;
        }

        if (patternLevel == "+") {
            ++patternIndex;
            ++topicIndex;
            continue;
        }

        if (patternLevel != topicLevel) {
            return false;
        }

        ++patternIndex;
        ++topicIndex;
    }

    if (patternIndex == patternLevels.size() && topicIndex == topicLevels.size()) {
        return true;
    }

    if (patternIndex == patternLevels.size()) {
        return false;
    }

    while (patternIndex < patternLevels.size() && patternLevels[patternIndex] == "#") {
        ++patternIndex;
    }

    return patternIndex == patternLevels.size();
}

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
    for (auto* listener : m_listeners) {
        if (listener) {
            listener->onBusMessage(message);
        }
    }

    const std::unordered_set<HyBusListener*> broadcastListeners(
        m_listeners.begin(),
        m_listeners.end());

    for (const auto& [pattern, listener] : m_subscriptions) {
        if (!listener) {
            continue;
        }

        if (broadcastListeners.count(listener) > 0) {
            continue;
        }

        if (TopicMatcher::matches(pattern, message.topic)) {
            listener->onBusMessage(message);
        }
    }
}

} // namespace huayan::Messaging
