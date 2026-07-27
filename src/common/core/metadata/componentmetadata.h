#ifndef HUAYAN_CORE_METADATA_COMPONENTMETADATA_H
#define HUAYAN_CORE_METADATA_COMPONENTMETADATA_H

#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class ComponentMetadata
{
public:
    QString type;
    QString title;
    QString category;
    QString designerGroup;
    QString runtimeEntry;
    QString designerEntryUri;
    QVariantMap defaultProperties;
    QVariantMap editableProperties;
    QVariantMap bindableProperties;
    QVariantMap actions;

    QJsonObject toJson() const;
    QVariantMap toVariantMap() const;

    static ComponentMetadata fromJson(const QJsonObject &json);
    static ComponentMetadata fromVariantMap(const QVariantMap &map);
    static ComponentMetadata fromComponentJson(const QJsonObject &json);
};

class ComponentMetadataRegistry
{
public:
    static ComponentMetadataRegistry &builtins();

    // ADR-HY-001: 启动时从 JSON 资产目录加载组件，覆盖 C++ 内置注册
    static void loadBuiltinAssetCatalog();

    void registerMetadata(const ComponentMetadata &metadata);
    bool contains(const QString &type) const;
    ComponentMetadata metadataFor(const QString &type) const;
    QStringList types() const;
    QVariantList allMetadata() const;

private:
    ComponentMetadataRegistry();
    void registerBuiltins();

    QHash<QString, ComponentMetadata> m_metadata;
};

#endif // HUAYAN_CORE_METADATA_COMPONENTMETADATA_H
