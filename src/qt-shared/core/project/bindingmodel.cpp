#include "bindingmodel.h"

QJsonObject BindingModel::toJson() const
{
    QJsonObject json;
    json["id"] = id;
    json["sourceType"] = sourceType;
    json["sourceRef"] = sourceRef;
    json["sourcePath"] = sourcePath;
    json["targetProperty"] = targetProperty;
    json["transformExpression"] = transformExpression;
    json["enabled"] = enabled;
    json["options"] = QJsonObject::fromVariantMap(options);
    return json;
}

QVariantMap BindingModel::toVariantMap() const
{
    return toJson().toVariantMap();
}

BindingModel BindingModel::fromJson(const QJsonObject &json)
{
    BindingModel model;
    model.id = json.value("id").toString();
    model.sourceType = json.value("sourceType").toString();
    model.sourceRef = json.value("sourceRef").toString();
    model.sourcePath = json.value("sourcePath").toString();
    model.targetProperty = json.value("targetProperty").toString();
    model.transformExpression = json.value("transformExpression").toString();
    model.enabled = json.value("enabled").toBool(true);
    model.options = json.value("options").toObject().toVariantMap();
    return model;
}

BindingModel BindingModel::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}
