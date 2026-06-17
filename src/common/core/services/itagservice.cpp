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
