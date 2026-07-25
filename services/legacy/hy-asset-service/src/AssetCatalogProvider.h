// AssetCatalogProvider — 静态工业资产目录读取内核
// 职责：读取 catalog.json 并解析 components / templates / kits
// 不包含 CLI 输出逻辑，纯数据层

#pragma once

#include <QString>
#include <QJsonObject>
#include <QJsonArray>

struct AssetComponent {
    QString id;
    QString type;
    QString name;
    QString category;
    QString description;
    int defaultWidth = 0;
    int defaultHeight = 0;
    QString runtimeEntryUri;
    QString designerEntryUri;
};

struct AssetTemplate {
    QString id;
    QString name;
    QString kind;
    QString industry;
    QString scenario;
    QString description;
    int pageCount = 0;
};

struct AssetKit {
    QString id;
    QString name;
    QString scenario;
    QString description;
};

class AssetCatalogProvider {
public:
    explicit AssetCatalogProvider(const QString &catalogDir = "assets/resources/industrial-assets");

    QString catalogDir() const { return m_catalogDir; }
    QString lastError() const { return m_lastError; }

    bool load();
    bool isValid() const;

    QJsonObject catalog() const { return m_catalog; }
    QString catalogId() const;
    QString catalogName() const;
    QString catalogVersion() const;

    QVector<AssetComponent> components() const { return m_components; }
    QVector<AssetTemplate>  templates()  const { return m_templates; }
    QVector<AssetKit>       kits()       const { return m_kits; }

    int componentCount() const { return m_components.size(); }
    int templateCount()  const { return m_templates.size(); }
    int kitCount()       const { return m_kits.size(); }

private:
    QJsonObject readJsonFile(const QString &path);

    QString m_catalogDir;
    QString m_lastError;
    QJsonObject m_catalog;

    QVector<AssetComponent> m_components;
    QVector<AssetTemplate>  m_templates;
    QVector<AssetKit>       m_kits;
};
