#ifndef HUAYAN_CORE_PROJECT_WIDGETINSTANCEMODEL_H
#define HUAYAN_CORE_PROJECT_WIDGETINSTANCEMODEL_H

#include <QJsonObject>
#include <QString>
#include <QVariantMap>

class WidgetInstanceModel
{
public:
    QString id;
    QString type;
    double x = 0.0;
    double y = 0.0;
    double width = 0.0;
    double height = 0.0;
    QVariantMap properties;
    QVariantMap bindings;
    QVariantMap actions;

    QJsonObject toJson() const;
    QVariantMap toVariantMap() const;

    static WidgetInstanceModel fromJson(const QJsonObject &json);
    static WidgetInstanceModel fromVariantMap(const QVariantMap &map);
};

#endif // HUAYAN_CORE_PROJECT_WIDGETINSTANCEMODEL_H
