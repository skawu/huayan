#include "pagemodel.h"

#include <QJsonArray>

QJsonObject PageModel::toJson() const
{
    QJsonObject json;
    json["id"] = id;
    json["title"] = title;
    json["width"] = width;
    json["height"] = height;
    json["background"] = QJsonObject::fromVariantMap(background);

    QJsonArray itemArray;
    for (const WidgetInstanceModel &item : items) {
        itemArray.append(item.toJson());
    }
    json["items"] = itemArray;
    return json;
}

QVariantMap PageModel::toVariantMap() const
{
    return toJson().toVariantMap();
}

PageModel PageModel::fromJson(const QJsonObject &json)
{
    PageModel model;
    model.id = json.value("id").toString();
    model.title = json.value("title").toString();
    model.width = json.value("width").toInt();
    model.height = json.value("height").toInt();
    model.background = json.value("background").toObject().toVariantMap();

    const QJsonArray itemArray = json.value("items").toArray();
    for (const QJsonValue &value : itemArray) {
        if (value.isObject()) {
            model.items.append(WidgetInstanceModel::fromJson(value.toObject()));
        }
    }

    return model;
}

PageModel PageModel::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}
