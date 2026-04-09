#ifndef HUAYAN_CORE_PROJECT_BINDINGMODEL_H
#define HUAYAN_CORE_PROJECT_BINDINGMODEL_H

#include <QJsonObject>
#include <QString>
#include <QVariantMap>

class BindingModel
{
public:
    QString id;
    QString sourceType;
    QString sourceRef;
    QString sourcePath;
    QString targetProperty;
    QString transformExpression;
    bool enabled = true;
    QVariantMap options;

    QJsonObject toJson() const;
    QVariantMap toVariantMap() const;

    static BindingModel fromJson(const QJsonObject &json);
    static BindingModel fromVariantMap(const QVariantMap &map);
};

#endif // HUAYAN_CORE_PROJECT_BINDINGMODEL_H
