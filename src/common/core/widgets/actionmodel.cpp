#include "actionmodel.h"

QJsonObject ActionModel::toJson() const
{
    QJsonObject json;
    json["id"] = id;
    json["type"] = type;
    json["title"] = title;
    json["trigger"] = trigger;
    json["enabled"] = enabled;
    json["parameters"] = QJsonObject::fromVariantMap(parameters);
    return json;
}

QVariantMap ActionModel::toVariantMap() const
{
    return toJson().toVariantMap();
}

ActionModel ActionModel::fromJson(const QJsonObject &json)
{
    ActionModel model;
    model.id = json.value("id").toString();
    model.type = json.value("type").toString();
    model.title = json.value("title").toString();
    model.trigger = json.value("trigger").toString();
    model.enabled = json.value("enabled").toBool(true);
    model.parameters = json.value("parameters").toObject().toVariantMap();
    return model;
}

ActionModel ActionModel::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}
