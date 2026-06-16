#include "HyTagService.h"

namespace Huayan::Tags {

HyTagService::HyTagService(QObject* parent)
    : QObject(parent)
{
}

bool HyTagService::hasTag(const QString& tagId) const
{
    return m_values.contains(tagId);
}

QVariant HyTagService::value(const QString& tagId) const
{
    return m_values.value(tagId).value;
}

HyTagValue HyTagService::tagValue(const QString& tagId) const
{
    return m_values.value(tagId);
}

void HyTagService::consumeBusMessage(const Huayan::Messaging::HyBusMessage& message)
{
    const auto tagId = message.payload.value(QStringLiteral("tagId")).toString();
    if (tagId.isEmpty()) {
        return;
    }

    HyTagValue tagValue;
    tagValue.tagId = tagId;
    tagValue.value = message.payload.value(QStringLiteral("value"));
    tagValue.quality = message.payload.value(QStringLiteral("quality"), QStringLiteral("Unknown")).toString();
    tagValue.timestamp = message.timestamp;

    m_values.insert(tagId, tagValue);
    emit tagValueChanged(tagId, tagValue.value);
}

} // namespace Huayan::Tags
