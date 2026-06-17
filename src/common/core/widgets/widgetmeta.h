#ifndef HUAYAN_CORE_WIDGETS_WIDGETMETA_H
#define HUAYAN_CORE_WIDGETS_WIDGETMETA_H

#include <QSizeF>
#include <QString>
#include <QVariantMap>

class WidgetMeta
{
public:
    QString type;
    QString displayName;
    QString category;
    QString moduleUri;
    QString qmlTypeName;
    QSizeF defaultSize;
    QVariantMap defaultProperties;
    QVariantMap propertySchema;

    QVariantMap toVariantMap() const;
};

#endif // HUAYAN_CORE_WIDGETS_WIDGETMETA_H
