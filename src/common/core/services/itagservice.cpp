#include "itagservice.h"

ITagService::ITagService(QObject *parent)
    : QObject(parent)
{
}

ITagService::~ITagService() = default;

bool ITagService::updateTagValueWithQuality(const QString &name, const QVariant &value, TagQuality quality)
{
    Q_UNUSED(quality);
    return updateTagValue(name, value);
}

bool ITagService::updateTagSample(const QString &name, const QVariant &value,
                                  TagQuality quality, qint64 timestampMs,
                                  const QString &source)
{
    // 默认实现无法保真样本时间戳/来源 ⇒ 退回值+质量更新，并显式忽略未支持的入参。
    Q_UNUSED(timestampMs);
    Q_UNUSED(source);
    return updateTagValueWithQuality(name, value, quality);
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
