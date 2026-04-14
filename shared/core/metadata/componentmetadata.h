#ifndef HUAYAN_CORE_METADATA_COMPONENTMETADATA_H
#define HUAYAN_CORE_METADATA_COMPONENTMETADATA_H

#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

class ComponentMetadata
{
public:
    QString type;
    QString title;
    QString category;
    QString designerGroup;
    QString runtimeEntry;
    QVariantMap defaultProperties;
    QVariantMap editableProperties;
    QVariantMap bindableProperties;
    QVariantMap actions;

    QJsonObject toJson() const;
    QVariantMap toVariantMap() const;

    static ComponentMetadata fromJson(const QJsonObject &json);
    static ComponentMetadata fromVariantMap(const QVariantMap &map);
};

class ComponentMetadataRegistry
{
public:
    void registerMetadata(const ComponentMetadata &metadata);
    bool contains(const QString &type) const;
    ComponentMetadata metadataFor(const QString &type) const;
    QStringList types() const;

private:
    QHash<QString, ComponentMetadata> m_metadata;
};

#endif // HUAYAN_CORE_METADATA_COMPONENTMETADATA_H
