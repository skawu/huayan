#include "itagservice.h"

ITagService::ITagService(QObject *parent)
    : QObject(parent)
{
}

ITagService::~ITagService() = default;

bool ITagService::updateTagValueWithQuality(const QString &name, const QVariant &value,
                                            TagQuality quality)
{
    Q_UNUSED(quality);
    return updateTagValue(name, value);
}

bool ITagService::updateTagSample(const QString &name, const QVariant &value,
                                  TagQuality quality, qint64 timestampMs,
                                  const QString &source)
{
    Q_UNUSED(timestampMs);
    Q_UNUSED(source);
    return updateTagValueWithQuality(name, value, quality);
}

bool ITagService::updateRuntimeSample(const QString &name, const QVariant &value,
                                      SampleQuality quality, qint64 timestampMs,
                                      const QString &source)
{
    // Compatibility fallback for implementations that have not yet migrated
    // their storage. It deliberately projects only at this legacy boundary.
    const TagQuality legacy = presentationTagQuality(
        quality, TagFreshness::Fresh, TagConnectivity::Connected);
    return updateTagSample(name, value, legacy, timestampMs, source);
}

bool ITagService::updateTagFreshness(const QString &name, TagFreshness freshness)
{
    Q_UNUSED(name);
    Q_UNUSED(freshness);
    return false;
}

bool ITagService::updateTagConnectivity(const QString &name,
                                        TagConnectivity connectivity)
{
    Q_UNUSED(name);
    Q_UNUSED(connectivity);
    return false;
}

bool ITagService::updateTagQuality(const QString &name, TagQuality quality)
{
    Q_UNUSED(name);
    Q_UNUSED(quality);
    return false;
}

QString ITagService::getTagQuality(const QString &name) const
{
    Q_UNUSED(name);
    return QString();
}

QVariantMap ITagService::getTagCurrentState(const QString &name) const
{
    return getTagInfo(name);
}
