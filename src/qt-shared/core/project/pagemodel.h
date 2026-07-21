#ifndef HUAYAN_CORE_PROJECT_PAGEMODEL_H
#define HUAYAN_CORE_PROJECT_PAGEMODEL_H

#include "widgetinstancemodel.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QVariantMap>

class PageModel
{
public:
    QString id;
    QString title;
    int width = 0;
    int height = 0;
    QVariantMap background;
    QList<WidgetInstanceModel> items;

    QJsonObject toJson() const;
    QVariantMap toVariantMap() const;

    static PageModel fromJson(const QJsonObject &json);
    static PageModel fromVariantMap(const QVariantMap &map);
};

#endif // HUAYAN_CORE_PROJECT_PAGEMODEL_H
