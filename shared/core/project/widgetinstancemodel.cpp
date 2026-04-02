#include "widgetinstancemodel.h"

#include <QJsonDocument>
#include <QJsonObject>

namespace {
QJsonObject variantMapToJsonObject(const QVariantMap &map)
{
    return QJsonObject::fromVariantMap(map);
}
}

QJsonObject WidgetInstanceModel::toJson() const
{
    QJsonObject json;
    json["id"] = id;
    json["type"] = type;
    json["x"] = x;
    json["y"] = y;
    json["width"] = width;
    json["height"] = height;
    json["properties"] = variantMapToJsonObject(properties);
    json["bindings"] = variantMapToJsonObject(bindings);
    json["actions"] = variantMapToJsonObject(actions);
    return json;
}

QVariantMap WidgetInstanceModel::toVariantMap() const
{
    return toJson().toVariantMap();
}

WidgetInstanceModel WidgetInstanceModel::fromJson(const QJsonObject &json)
{
    WidgetInstanceModel model;
    model.id = json.value("id").toString();
    model.type = json.value("type").toString();
    model.x = json.value("x").toDouble();
    model.y = json.value("y").toDouble();
    model.width = json.value("width").toDouble();
    model.height = json.value("height").toDouble();
    model.properties = json.value("properties").toObject().toVariantMap();
    model.bindings = json.value("bindings").toObject().toVariantMap();
    model.actions = json.value("actions").toObject().toVariantMap();
    return model;
}

WidgetInstanceModel WidgetInstanceModel::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}
