#include "projecttagmodel.h"

#include <QJsonValue>

QJsonObject ProjectTagModel::toJson() const
{
    QJsonObject json;
    json["name"] = name;
    json["dataType"] = dataType;
    json["value"] = QJsonValue::fromVariant(value);
    json["description"] = description;
    json["isValid"] = isValid;
    return json;
}

QVariantMap ProjectTagModel::toVariantMap() const
{
    return toJson().toVariantMap();
}

ProjectTagModel ProjectTagModel::fromJson(const QJsonObject &json)
{
    ProjectTagModel model;
    model.name = json.value("name").toString();
    model.dataType = json.value("dataType").toString("double");
    model.value = json.value("value").toVariant();
    model.description = json.value("description").toString();
    model.isValid = json.contains("isValid") ? json.value("isValid").toBool(true) : true;
    return model;
}

ProjectTagModel ProjectTagModel::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}
