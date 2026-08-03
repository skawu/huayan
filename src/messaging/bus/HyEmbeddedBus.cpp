#include "HyEmbeddedBus.h"

#include <algorithm>
#include <unordered_set>

namespace Huayan::Messaging {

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
    if (!listener) {
        return;
    }

    const std::lock_guard<std::mutex> guard(m_mutex);
    // 重复注册幂等：同一广播 listener 只保留一份登记。
    if (std::find(m_listeners.begin(), m_listeners.end(), listener) != m_listeners.end()) {
        return;
    }
    m_listeners.push_back(listener);
}

void HyEmbeddedBus::removeListener(HyBusListener* listener)
{
    if (!listener) {
        return;
    }

    const std::lock_guard<std::mutex> guard(m_mutex);
    m_listeners.erase(std::remove(m_listeners.begin(), m_listeners.end(), listener),
                      m_listeners.end());
}

void HyEmbeddedBus::subscribe(const std::string& pattern, HyBusListener* listener)
{
    if (!listener) {
        return;
    }

    const std::lock_guard<std::mutex> guard(m_mutex);
    // 重复订阅幂等：同一 (pattern, listener) 组合只保留一份登记。
    auto [begin, end] = m_subscriptions.equal_range(pattern);
    for (auto it = begin; it != end; ++it) {
        if (it->second == listener) {
            return;
        }
    }
    m_subscriptions.emplace(pattern, listener);
}

void HyEmbeddedBus::unsubscribe(const std::string& pattern, HyBusListener* listener)
{
    if (!listener) {
        return;
    }

    const std::lock_guard<std::mutex> guard(m_mutex);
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
    // 步骤 1：持锁生成快照，绝不在持锁状态下回调 listener。
    std::vector<HyBusListener*> targets;
    {
        const std::lock_guard<std::mutex> guard(m_mutex);

        targets.reserve(m_listeners.size() + m_subscriptions.size());

        std::unordered_set<HyBusListener*> seen;
        seen.reserve(m_listeners.size() + m_subscriptions.size());

        for (auto* listener : m_listeners) {
            if (listener && seen.insert(listener).second) {
                targets.push_back(listener);
            }
        }

        for (const auto& [pattern, listener] : m_subscriptions) {
            if (!listener) {
                continue;
            }
            if (seen.count(listener) > 0) {
                continue;
            }
            if (TopicMatcher::matches(pattern, message.topic)) {
                seen.insert(listener);
                targets.push_back(listener);
            }
        }
    }

    // 步骤 2：释放锁后回调。listener 内部可安全再次 publish/subscribe/unsubscribe。
    for (auto* listener : targets) {
        listener->onBusMessage(message);
    }
}

std::size_t HyEmbeddedBus::listenerCount() const
{
    const std::lock_guard<std::mutex> guard(m_mutex);
    return m_listeners.size();
}

std::size_t HyEmbeddedBus::subscriptionCount() const
{
    const std::lock_guard<std::mutex> guard(m_mutex);
    return m_subscriptions.size();
}

} // namespace Huayan::Messaging
