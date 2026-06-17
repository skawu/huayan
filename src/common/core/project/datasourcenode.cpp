#include "datasourcenode.h"

QJsonObject DataSourceNode::toJson() const
{
    QJsonObject json;
    json["type"] = type;
    json["id"] = id;
    json["label"] = label;
    json["enabled"] = enabled;
    json["config"] = QJsonObject::fromVariantMap(config);
    json["tagMappings"] = QJsonArray::fromVariantList(tagMappings);
    json["pollingIntervalMs"] = pollingIntervalMs;
    return json;
}

QVariantMap DataSourceNode::toVariantMap() const
{
    return toJson().toVariantMap();
}

DataSourceNode DataSourceNode::fromJson(const QJsonObject &json)
{
    DataSourceNode node;
    node.type = json.value("type").toString();
    node.id = json.value("id").toString();
    node.label = json.value("label").toString();
    node.enabled = json.value("enabled").toBool(true);
    node.config = json.value("config").toObject().toVariantMap();
    node.tagMappings = json.value("tagMappings").toArray().toVariantList();
    node.pollingIntervalMs = json.value("pollingIntervalMs").toInt(1000);
    return node;
}

DataSourceNode DataSourceNode::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}

QList<DataSourceNode> DataSourceNode::listFromJson(const QJsonArray &array)
{
    QList<DataSourceNode> nodes;
    for (const QJsonValue &val : array) {
        if (val.isObject()) {
            nodes.append(fromJson(val.toObject()));
        }
    }
    return nodes;
}

QJsonArray DataSourceNode::listToJson(const QList<DataSourceNode> &nodes)
{
    QJsonArray array;
    for (const DataSourceNode &node : nodes) {
        array.append(node.toJson());
    }
    return array;
}

bool DataSourceNode::isValidType() const
{
    return supportedTypes().contains(type);
}

QStringList DataSourceNode::supportedTypes()
{
    return {
        QStringLiteral("mock"),
        QStringLiteral("static"),
        QStringLiteral("modbusTcp"),
        QStringLiteral("modbusRtu"),
        QStringLiteral("mqtt"),
        QStringLiteral("opcua")
    };
}
