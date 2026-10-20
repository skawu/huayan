#pragma once

#include <huayan/application/assets/AssetRegistry.h>
#include <huayan/application/assets/IndustrialAssetCatalog.h>

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

namespace huayan::application::assets {

struct DesignerTemplateCatalogItem {
    std::string id;
    std::string name;
    std::string industry;
    std::string scenario;
    std::string description;
    std::string kind;
    int width{1920};
    int height{1080};
};

struct DesignerKitCatalogItem {
    std::string id;
    std::string name;
    std::string industry;
    std::string scenario;
    std::string description;
    std::vector<std::string> componentIds;
};

struct DesignerComponentCatalogItem {
    std::string id;
    std::string type;
    std::string name;
    std::string category;
    std::string description;
    std::string designerEntryUri;
    std::string runtimeEntryUri;
    int defaultWidth{160};
    int defaultHeight{100};
};

struct DesignerAssetCatalogSnapshot {
    std::vector<DesignerTemplateCatalogItem> templates;
    std::vector<DesignerKitCatalogItem> kits;
    std::vector<DesignerComponentCatalogItem> components;
};

[[nodiscard]] inline DesignerAssetCatalogSnapshot makeDesignerAssetCatalogSnapshot(const AssetRegistry& registry)
{
    DesignerAssetCatalogSnapshot snapshot;

    for (const auto& templ : registry.templates()) {
        snapshot.templates.push_back(DesignerTemplateCatalogItem{
            .id = templ.id.value,
            .name = templ.name,
            .industry = templ.industry,
            .scenario = templ.scenario,
            .description = templ.description,
            .kind = std::string{domain::assets::toString(templ.kind)},
            .width = templ.resolution.width,
            .height = templ.resolution.height,
        });
    }

    for (const auto& kit : registry.kits()) {
        DesignerKitCatalogItem item;
        item.id = kit.id.value;
        item.name = kit.name;
        item.industry = kit.industry;
        item.scenario = kit.scenario;
        item.description = kit.description;
        for (const auto& component : kit.components) {
            item.componentIds.push_back(component.id.value);
        }
        snapshot.kits.push_back(std::move(item));
    }

    for (const auto& component : registry.components()) {
        snapshot.components.push_back(DesignerComponentCatalogItem{
            .id = component.id.value,
            .type = component.type,
            .name = component.name,
            .category = component.category,
            .description = component.description,
            .designerEntryUri = component.designerEntryUri,
            .runtimeEntryUri = component.runtimeEntryUri,
            .defaultWidth = component.defaultSize.width,
            .defaultHeight = component.defaultSize.height,
        });
    }

    return snapshot;
}

// 从磁盘上的工业资产包（ADR-HY-012 的 builtin-asset-package：catalog.json +
// components/、kits/、templates/ 下的定义 JSON）离线解析出只读目录投影。
// 仅由 C++ 侧调用一次；QML 只消费返回的快照，不读磁盘、不解析深层 JSON、
// 不建立第二目录（满足 ADR-HY-012 §8 / §兼容要求 5）。
// 包目录缺失或 manifest 无效时返回 std::nullopt，调用方回退到 bootstrap。
[[nodiscard]] inline std::optional<DesignerAssetCatalogSnapshot> makeDesignerAssetCatalogSnapshotFromPackage(const QString& packageDir)
{
    const QDir dir(packageDir);
    QFile catalogFile(dir.filePath(QStringLiteral("catalog.json")));
    if (!catalogFile.exists() || !catalogFile.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }
    const QJsonDocument catalogDoc = QJsonDocument::fromJson(catalogFile.readAll());
    if (!catalogDoc.isObject()) {
        return std::nullopt;
    }
    const QJsonObject catalog = catalogDoc.object();

    auto readJson = [&dir](const QString& relativePath) -> QJsonObject {
        QFile f(dir.filePath(relativePath));
        if (!f.open(QIODevice::ReadOnly)) {
            return {};
        }
        const QJsonDocument d = QJsonDocument::fromJson(f.readAll());
        return d.isObject() ? d.object() : QJsonObject{};
    };

    DesignerAssetCatalogSnapshot snapshot;

    for (const auto& v : catalog.value(QStringLiteral("components")).toArray()) {
        const QJsonObject o = readJson(v.toString());
        if (o.isEmpty()) {
            continue;
        }
        const QJsonObject sz = o.value(QStringLiteral("defaultSize")).toObject();
        snapshot.components.push_back(DesignerComponentCatalogItem{
            .id = o.value(QStringLiteral("id")).toString().toStdString(),
            .type = o.value(QStringLiteral("type")).toString().toStdString(),
            .name = o.value(QStringLiteral("name")).toString().toStdString(),
            .category = o.value(QStringLiteral("category")).toString().toStdString(),
            .description = o.value(QStringLiteral("description")).toString().toStdString(),
            .designerEntryUri = o.value(QStringLiteral("designerEntryUri")).toString().toStdString(),
            .runtimeEntryUri = o.value(QStringLiteral("runtimeEntryUri")).toString().toStdString(),
            .defaultWidth = sz.value(QStringLiteral("width")).toInt(160),
            .defaultHeight = sz.value(QStringLiteral("height")).toInt(100),
        });
    }

    for (const auto& v : catalog.value(QStringLiteral("kits")).toArray()) {
        const QJsonObject o = readJson(v.toString());
        if (o.isEmpty()) {
            continue;
        }
        DesignerKitCatalogItem kit;
        kit.id = o.value(QStringLiteral("id")).toString().toStdString();
        kit.name = o.value(QStringLiteral("name")).toString().toStdString();
        kit.industry = o.value(QStringLiteral("industry")).toString().toStdString();
        kit.scenario = o.value(QStringLiteral("scenario")).toString().toStdString();
        kit.description = o.value(QStringLiteral("description")).toString().toStdString();
        for (const auto& c : o.value(QStringLiteral("components")).toArray()) {
            const QString cid = c.toObject().value(QStringLiteral("id")).toString();
            if (!cid.isEmpty()) {
                kit.componentIds.push_back(cid.toStdString());
            }
        }
        snapshot.kits.push_back(std::move(kit));
    }

    for (const auto& v : catalog.value(QStringLiteral("templates")).toArray()) {
        const QJsonObject o = readJson(v.toString());
        if (o.isEmpty()) {
            continue;
        }
        const QJsonObject res = o.value(QStringLiteral("resolution")).toObject();
        snapshot.templates.push_back(DesignerTemplateCatalogItem{
            .id = o.value(QStringLiteral("id")).toString().toStdString(),
            .name = o.value(QStringLiteral("name")).toString().toStdString(),
            .industry = o.value(QStringLiteral("industry")).toString().toStdString(),
            .scenario = o.value(QStringLiteral("scenario")).toString().toStdString(),
            .description = o.value(QStringLiteral("description")).toString().toStdString(),
            .kind = o.value(QStringLiteral("kind")).toString().toStdString(),
            .width = res.value(QStringLiteral("width")).toInt(1920),
            .height = res.value(QStringLiteral("height")).toInt(1080),
        });
    }

    return snapshot;
}

[[nodiscard]] inline DesignerAssetCatalogSnapshot makeBuiltinDesignerAssetCatalogSnapshot()
{
    const auto registry = makeBuiltinIndustrialAssetRegistry();
    return makeDesignerAssetCatalogSnapshot(registry);
}

}  // namespace huayan::application::assets
