#ifndef HUAYAN_CORE_PROJECT_ACTIONMODEL_H
#define HUAYAN_CORE_PROJECT_ACTIONMODEL_H

#include <QJsonObject>
#include <QString>
#include <QVariantMap>

class ActionModel
{
public:
    QString id;
    QString type;
    QString title;
    QString trigger;
    bool enabled = true;
    QVariantMap parameters;

    QJsonObject toJson() const;
    QVariantMap toVariantMap() const;

    static ActionModel fromJson(const QJsonObject &json);
    static ActionModel fromVariantMap(const QVariantMap &map);
};

#endif // HUAYAN_CORE_PROJECT_ACTIONMODEL_H
