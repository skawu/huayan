#include "HyTagService.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace Huayan::Tags {

bool HyTagService::registerTag(const std::string& id, const std::string& type,
                                const std::string& unit, const std::string& description)
{
    if (id.empty() || hasTag(id)) {
        return false;
    }

    TagInfo info;
    info.id = id;
    info.type = type;
    info.unit = unit;
    info.description = description;
    info.lastTimestamp = std::chrono::system_clock::time_point{};

    m_storage.emplace(id, std::move(info));
    // Also create an empty value entry so hasTag() / value() work.
    m_values.try_emplace(id, HyTagValue{});
    return true;
}

bool HyTagService::unregisterTag(const std::string& id)
{
    const auto storageIt = m_storage.find(id);
    if (storageIt == m_storage.end()) {
        return false;
    }
    m_storage.erase(storageIt);
    m_values.erase(id);
    return true;
}

bool HyTagService::hasTag(const std::string& tagId) const
{
    return m_storage.find(tagId) != m_storage.end();
}

Huayan::Core::HyValue HyTagService::value(const std::string& tagId) const
{
    const auto it = m_values.find(tagId);
    if (it == m_values.end()) {
        return {};
    }
    return it->second.value;
}

HyTagValue HyTagService::tagValue(const std::string& tagId) const
{
    const auto it = m_values.find(tagId);
    if (it == m_values.end()) {
        return {};
    }
    return it->second;
}

TagInfo HyTagService::tagInfo(const std::string& tagId) const
{
    const auto it = m_storage.find(tagId);
    if (it == m_storage.end()) {
        return {};
    }
    return it->second;
}

std::vector<std::string> HyTagService::listTags() const
{
    std::vector<std::string> result;
    result.reserve(m_storage.size());
    for (const auto& [id, _] : m_storage) {
        result.push_back(id);
    }
    return result;
}

std::vector<std::string> HyTagService::findTags(const std::string& pattern) const
{
    std::vector<std::string> result;
    for (const auto& [id, _] : m_storage) {
        if (wildcardMatch(pattern, id)) {
            result.push_back(id);
        }
    }
    return result;
}

void HyTagService::updateTagValue(const std::string& tagId,
                                   const Huayan::Core::HyValue& value,
                                   std::chrono::system_clock::time_point timestamp)
{
    auto valIt = m_values.find(tagId);
    if (valIt == m_values.end()) {
        return;
    }
    valIt->second.value = value;
    valIt->second.timestamp = timestamp;
    if (valIt->second.quality.empty()) {
        valIt->second.quality = "Good";
    }

    // Update TagInfo last value.
    auto storageIt = m_storage.find(tagId);
    if (storageIt != m_storage.end()) {
        storageIt->second.lastValue = value;
        storageIt->second.lastTimestamp = timestamp;
    }

    notifyListeners(tagId, value, timestamp);
    publishToBus(tagId, value, timestamp);
}

void HyTagService::addListener(HyTagValueListener* listener)
{
    if (listener) {
        m_listeners.push_back(listener);
    }
}

void HyTagService::setBus(Huayan::Messaging::HyEmbeddedBus* bus)
{
    m_bus = bus;
}

void HyTagService::onBusMessage(const Huayan::Messaging::HyBusMessage& message)
{
    // Try to extract tagId from topic "tags/{tagId}" if not in payload.
    std::string tagId;
    const auto tagIt = message.payload.find("tagId");
    if (tagIt != message.payload.end()) {
        if (const auto* s = std::get_if<std::string>(&tagIt->second)) {
            tagId = *s;
        }
    }

    // Fallback: extract tagId from topic (e.g. "tags/sensor.temp.001").
    if (tagId.empty()) {
        const auto prefix = std::string("tags/");
        if (message.topic.find(prefix) == 0) {
            tagId = message.topic.substr(prefix.size());
        }
    }

    if (tagId.empty()) {
        return;
    }

    // Parse incoming value from payload or string body.
    Huayan::Core::HyValue incomingValue;
    bool hasValue = false;

    const auto valueIt = message.payload.find("value");
    if (valueIt != message.payload.end()) {
        incomingValue = valueIt->second;
        hasValue = true;
    }

    // Also try to parse payload as a simple string "value=X" or JSON.
    if (!hasValue && !message.payload.empty()) {
        for (const auto& [key, val] : message.payload) {
            if (key == "value") {
                incomingValue = val;
                hasValue = true;
                break;
            }
            // Check if a string variant holds "key=value" content.
            if (const auto* s = std::get_if<std::string>(&val)) {
                // Parse "value=X" format.
                if (s->find("value=") == 0) {
                    std::string numStr = s->substr(6);
                    // Try double first.
                    char* end = nullptr;
                    double d = std::strtod(numStr.c_str(), &end);
                    if (end != numStr.c_str() && *end == '\0') {
                        incomingValue = d;
                    } else {
                        incomingValue = *s;
                    }
                    hasValue = true;
                    break;
                }
            }
        }
    }

    if (!hasValue) {
        // If no explicit "value" key, treat the first payload entry as the value.
        if (!message.payload.empty()) {
            incomingValue = message.payload.begin()->second;
            hasValue = true;
        }
    }

    if (!hasValue) {
        return;
    }

    // Update quality from payload.
    std::string quality;
    const auto qualityIt = message.payload.find("quality");
    if (qualityIt != message.payload.end()) {
        if (const auto* q = std::get_if<std::string>(&qualityIt->second)) {
            quality = *q;
        }
    }

    auto& tv = m_values[tagId];
    tv.tagId = tagId;
    tv.value = incomingValue;
    tv.quality = quality.empty() ? "Good" : quality;
    tv.timestamp = message.timestamp;

    // Also update TagInfo storage.
    auto storageIt = m_storage.find(tagId);
    if (storageIt != m_storage.end()) {
        storageIt->second.lastValue = incomingValue;
        storageIt->second.lastTimestamp = message.timestamp;
    }

    notifyListeners(tagId, incomingValue, message.timestamp);
}

// ── private helpers ──────────────────────────────────────────

bool HyTagService::wildcardMatch(const std::string& pattern, const std::string& str)
{
    // Simple recursive/iterative wildcard matcher supporting * and ?.
    std::size_t pi = 0, si = 0;
    std::size_t starPi = std::string::npos, starSi = 0;

    while (si < str.size()) {
        if (pi < pattern.size() && (pattern[pi] == '?' || pattern[pi] == str[si])) {
            ++pi;
            ++si;
        } else if (pi < pattern.size() && pattern[pi] == '*') {
            starPi = pi;
            starSi = si;
            ++pi;
        } else if (starPi != std::string::npos) {
            pi = starPi + 1;
            si = ++starSi;
        } else {
            return false;
        }
    }

    // Skip trailing '*' in pattern.
    while (pi < pattern.size() && pattern[pi] == '*') {
        ++pi;
    }
    return pi == pattern.size();
}

void HyTagService::notifyListeners(const std::string& tagId,
                                    const Huayan::Core::HyValue& value,
                                    std::chrono::system_clock::time_point timestamp)
{
    for (auto* listener : m_listeners) {
        if (listener) {
            listener->onTagValueChanged(tagId, value, timestamp);
        }
    }
}

void HyTagService::publishToBus(const std::string& tagId,
                                 const Huayan::Core::HyValue& value,
                                 std::chrono::system_clock::time_point timestamp)
{
    if (!m_bus) {
        return;
    }

    Huayan::Messaging::HyBusMessage msg;
    msg.topic = "tags/" + tagId;
    msg.timestamp = timestamp;
    msg.payload["tagId"] = tagId;
    msg.payload["value"] = value;
    msg.payload["quality"] = std::string("Good");

    m_bus->publish(msg);
}

} // namespace Huayan::Tags
