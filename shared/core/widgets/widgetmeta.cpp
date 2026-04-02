#include "widgetmeta.h"

QVariantMap WidgetMeta::toVariantMap() const
{
    QVariantMap map;
    map.insert(QStringLiteral("type"), type);
    map.insert(QStringLiteral("displayName"), displayName);
    map.insert(QStringLiteral("category"), category);
    map.insert(QStringLiteral("moduleUri"), moduleUri);
    map.insert(QStringLiteral("qmlTypeName"), qmlTypeName);
    map.insert(QStringLiteral("defaultWidth"), defaultSize.width());
    map.insert(QStringLiteral("defaultHeight"), defaultSize.height());
    map.insert(QStringLiteral("defaultProperties"), defaultProperties);
    map.insert(QStringLiteral("propertySchema"), propertySchema);
    return map;
}
