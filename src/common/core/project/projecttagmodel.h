#ifndef HUAYAN_CORE_PROJECT_PROJECTTAGMODEL_H
#define HUAYAN_CORE_PROJECT_PROJECTTAGMODEL_H

#include <QJsonObject>
#include <QString>
#include <QVariant>
#include <QVariantMap>

class ProjectTagModel
{
public:
    QString name;
    QString dataType = "double";
    QVariant value;
    QString description;
    bool isValid = true;

    QJsonObject toJson() const;
    QVariantMap toVariantMap() const;

    static ProjectTagModel fromJson(const QJsonObject &json);
    static ProjectTagModel fromVariantMap(const QVariantMap &map);
};

#endif // HUAYAN_CORE_PROJECT_PROJECTTAGMODEL_H
