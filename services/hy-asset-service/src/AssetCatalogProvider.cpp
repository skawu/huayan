#include "AssetCatalogProvider.h"

#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QDebug>

AssetCatalogProvider::AssetCatalogProvider(const QString &catalogDir)
    : m_catalogDir(catalogDir)
{
}

QJsonObject AssetCatalogProvider::readJsonFile(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        m_lastError = QString("Failed to open: %1").arg(path);
        qWarning() << m_lastError;
        return {};
    }
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    if (err.error != QJsonParseError::NoError) {
        m_lastError = QString("JSON parse error in %1: %2").arg(path, err.errorString());
        qWarning() << m_lastError;
        return {};
    }
    return doc.object();
}

bool AssetCatalogProvider::load() {
    m_components.clear();
    m_templates.clear();
    m_kits.clear();

    QString catalogPath = QDir(m_catalogDir).filePath("catalog.json");
    m_catalog = readJsonFile(catalogPath);
    if (m_catalog.isEmpty()) {
        if (m_lastError.isEmpty())
            m_lastError = QString("Failed to read catalog.json from %1").arg(m_catalogDir);
        return false;
    }

    // Parse components
    QJsonArray compArr = m_catalog.value("components").toArray();
    for (const auto &v : compArr) {
        QString relPath = v.toString();
        QJsonObject obj = readJsonFile(QDir(m_catalogDir).filePath(relPath));
        if (obj.isEmpty()) continue;
        AssetComponent comp;
        comp.id               = obj.value("id").toString();
        comp.type             = obj.value("type").toString();
        comp.name             = obj.value("name").toString();
        comp.category         = obj.value("category").toString();
        comp.description      = obj.value("description").toString();
        QJsonObject sz        = obj.value("defaultSize").toObject();
        comp.defaultWidth     = sz.value("width").toInt();
        comp.defaultHeight    = sz.value("height").toInt();
        comp.runtimeEntryUri  = obj.value("runtimeEntryUri").toString();
        comp.designerEntryUri = obj.value("designerEntryUri").toString();
        m_components.append(comp);
    }

    // Parse templates
    QJsonArray tplArr = m_catalog.value("templates").toArray();
    for (const auto &v : tplArr) {
        QString relPath = v.toString();
        QJsonObject obj = readJsonFile(QDir(m_catalogDir).filePath(relPath));
        if (obj.isEmpty()) continue;
        AssetTemplate tpl;
        tpl.id          = obj.value("id").toString();
        tpl.name        = obj.value("name").toString();
        tpl.kind        = obj.value("kind").toString();
        tpl.industry    = obj.value("industry").toString();
        tpl.scenario    = obj.value("scenario").toString();
        tpl.description = obj.value("description").toString();
        tpl.pageCount   = obj.value("pages").toArray().size();
        m_templates.append(tpl);
    }

    // Parse kits
    QJsonArray kitArr = m_catalog.value("kits").toArray();
    for (const auto &v : kitArr) {
        QString relPath = v.toString();
        QJsonObject obj = readJsonFile(QDir(m_catalogDir).filePath(relPath));
        if (obj.isEmpty()) continue;
        AssetKit kit;
        kit.id          = obj.value("id").toString();
        kit.name        = obj.value("name").toString();
        kit.scenario    = obj.value("scenario").toString();
        kit.description = obj.value("description").toString();
        m_kits.append(kit);
    }

    return true;
}

bool AssetCatalogProvider::isValid() const {
    return !m_catalog.isEmpty() && !m_catalog.value("id").toString().isEmpty();
}

QString AssetCatalogProvider::catalogId() const {
    return m_catalog.value("id").toString();
}

QString AssetCatalogProvider::catalogName() const {
    return m_catalog.value("name").toString();
}

QString AssetCatalogProvider::catalogVersion() const {
    return m_catalog.value("version").toString();
}
