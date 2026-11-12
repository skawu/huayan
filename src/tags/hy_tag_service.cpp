#include "hy_tag_service.h"

namespace huayan::Tags {

bool HyTagService::hasTag(const std::string& tagId) const
{
    return m_values.find(tagId) != m_values.end();
}

huayan::Core::HyValue HyTagService::value(const std::string& tagId) const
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

void HyTagService::addListener(HyTagValueListener* listener)
{
    if (listener) {
        m_listeners.push_back(listener);
    }
}

void HyTagService::onBusMessage(const huayan::Messaging::HyBusMessage& message)
{
    const auto tagIt = message.payload.find("tagId");
    if (tagIt == message.payload.end()) {
        return;
    }

    const auto* tagId = std::get_if<std::string>(&tagIt->second);
    if (!tagId || tagId->empty()) {
        return;
    }

    HyTagValue tagValue;
    tagValue.tagId = *tagId;

    const auto valueIt = message.payload.find("value");
    if (valueIt != message.payload.end()) {
        tagValue.value = valueIt->second;
    }

    const auto qualityIt = message.payload.find("quality");
    if (qualityIt != message.payload.end()) {
        if (const auto* quality = std::get_if<std::string>(&qualityIt->second)) {
            tagValue.quality = *quality;
        }
    }
    if (tagValue.quality.empty()) {
        tagValue.quality = "Unknown";
    }

    tagValue.timestamp = message.timestamp;

    m_values.insert_or_assign(*tagId, tagValue);
    for (auto* listener : m_listeners) {
        if (listener) {
            listener->onTagValueChanged(*tagId, tagValue.value);
        }
    }
}

} // namespace huayan::Tags
