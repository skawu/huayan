#include "widgetinstancemodel.h"

#include <QJsonDocument>
#include <QJsonArray>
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

    QJsonArray bindingArray;
    for (const BindingModel &binding : bindingModels) {
        bindingArray.append(binding.toJson());
    }
    json["bindingModels"] = bindingArray;

    QJsonArray actionArray;
    for (const ActionModel &action : actionModels) {
        actionArray.append(action.toJson());
    }
    json["actionModels"] = actionArray;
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

    const QJsonArray bindingArray = json.value("bindingModels").toArray();
    for (const QJsonValue &value : bindingArray) {
        if (value.isObject()) {
            model.bindingModels.append(BindingModel::fromJson(value.toObject()));
        }
    }

    const QJsonArray actionArray = json.value("actionModels").toArray();
    for (const QJsonValue &value : actionArray) {
        if (value.isObject()) {
            model.actionModels.append(ActionModel::fromJson(value.toObject()));
        }
    }
    return model;
}

WidgetInstanceModel WidgetInstanceModel::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}
