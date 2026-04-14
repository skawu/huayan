#include "componentmetadata.h"

QJsonObject ComponentMetadata::toJson() const
{
    QJsonObject json;
    json["type"] = type;
    json["title"] = title;
    json["category"] = category;
    json["designerGroup"] = designerGroup;
    json["runtimeEntry"] = runtimeEntry;
    json["defaultProperties"] = QJsonObject::fromVariantMap(defaultProperties);
    json["editableProperties"] = QJsonObject::fromVariantMap(editableProperties);
    json["bindableProperties"] = QJsonObject::fromVariantMap(bindableProperties);
    json["actions"] = QJsonObject::fromVariantMap(actions);
    return json;
}

QVariantMap ComponentMetadata::toVariantMap() const
{
    return toJson().toVariantMap();
}

ComponentMetadata ComponentMetadata::fromJson(const QJsonObject &json)
{
    ComponentMetadata metadata;
    metadata.type = json.value("type").toString();
    metadata.title = json.value("title").toString();
    metadata.category = json.value("category").toString();
    metadata.designerGroup = json.value("designerGroup").toString();
    metadata.runtimeEntry = json.value("runtimeEntry").toString();
    metadata.defaultProperties = json.value("defaultProperties").toObject().toVariantMap();
    metadata.editableProperties = json.value("editableProperties").toObject().toVariantMap();
    metadata.bindableProperties = json.value("bindableProperties").toObject().toVariantMap();
    metadata.actions = json.value("actions").toObject().toVariantMap();
    return metadata;
}

ComponentMetadata ComponentMetadata::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}

void ComponentMetadataRegistry::registerMetadata(const ComponentMetadata &metadata)
{
    if (metadata.type.isEmpty()) {
        return;
    }
    m_metadata.insert(metadata.type, metadata);
}

bool ComponentMetadataRegistry::contains(const QString &type) const
{
    return m_metadata.contains(type);
}

ComponentMetadata ComponentMetadataRegistry::metadataFor(const QString &type) const
{
    return m_metadata.value(type);
}

QStringList ComponentMetadataRegistry::types() const
{
    return m_metadata.keys();
}
