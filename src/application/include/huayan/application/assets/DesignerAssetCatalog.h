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

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QHash>

#include <huayan/foundation/schema/SchemaValidator.h>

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
    std::string key;                              // 模板键（供 DesignerAssetTemplateFactory 查表），缺省由 id 推导
    std::vector<std::string> requiredKits;        // 模板依赖的套件 id 列表（供新建工程启用套件）
};

// Kit 是层级复用资产：除组件清单外，必须携带版本、组件钉定版本和
// 标签/告警/趋势模板。Designer 投影不得把这些语义截断成平铺 id 列表
//（HY-ARCH-MODEL-DESIGN-001 §16.4：Kit 聚合版本化资产引用）。
struct DesignerKitTagTemplate {
    std::string id;
    std::string name;
    std::string valueType;
    std::string unit;
};

struct DesignerKitCatalogItem {
    std::string id;
    std::string name;
    std::string version;
    std::string industry;
    std::string scenario;
    std::string description;
    std::vector<std::string> componentIds;
    std::vector<std::string> componentVersions;  // 与 componentIds 一一对应；空串表示未钉定
    std::vector<DesignerKitTagTemplate> tagTemplates;
    std::vector<std::string> alarmRules;
    std::vector<std::string> trendConfigs;
};

struct DesignerComponentBindingModel {
    std::string sourceRef;
    std::string targetProperty;
};

struct DesignerComponentCatalogItem {
    std::string id;
    std::string version;  // 组件定义版本：落位 sourceVersion 钉定与变更影响的权威来源
    std::string type;
    std::string name;
    std::string category;
    std::string description;
    std::string designerEntryUri;
    std::string runtimeEntryUri;
    int defaultWidth{160};
    int defaultHeight{100};
    std::vector<DesignerComponentBindingModel> bindingModels;  // 模型驱动绑定（sourceRef -> targetProperty）
    // Present only when the exact package definition supplied the property list.
    std::optional<std::vector<std::string>> bindablePropertyIds;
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
        item.version = kit.version.value;
        item.industry = kit.industry;
        item.scenario = kit.scenario;
        item.description = kit.description;
        for (const auto& component : kit.components) {
            item.componentIds.push_back(component.id.value);
            item.componentVersions.push_back(component.version.value);
        }
        for (const auto& tag : kit.tagTemplates) {
            item.tagTemplates.push_back(DesignerKitTagTemplate{
                tag.id, tag.name,
                std::string(domain::assets::toString(tag.dataType)), tag.unit});
        }
        item.alarmRules = kit.alarmRules;
        item.trendConfigs = kit.trendConfigs;
        snapshot.kits.push_back(std::move(item));
    }

    for (const auto& component : registry.components()) {
        snapshot.components.push_back(DesignerComponentCatalogItem{
            .id = component.id.value,
            .version = component.version.value,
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
    const QByteArray catalogBytes = catalogFile.readAll();
    const QJsonDocument catalogDoc = QJsonDocument::fromJson(catalogBytes);
    if (!catalogDoc.isObject()) {
        return std::nullopt;
    }
    const QJsonObject catalog = catalogDoc.object();

    // 完整性基准：catalog.resources[].sha256 作为每个定义文件的预期摘要（ADR-HY-012 §兼容要求）。
    QHash<QString, QString> expectedSha256;
    for (const auto& r : catalog.value(QStringLiteral("resources")).toArray()) {
        const QJsonObject o = r.toObject();
        const QString p = o.value(QStringLiteral("path")).toString();
        const QString h = o.value(QStringLiteral("sha256")).toString().toLower();
        if (!p.isEmpty() && !h.isEmpty()) {
            expectedSha256.insert(p, h);
        }
    }

    // schema 目录候选：仓库布局（包外 schemas/assets）、安装布局与包内自带。
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList schemaCandidates = {
        QDir(packageDir).filePath(QStringLiteral("schemas/assets")),
        QDir(packageDir).filePath(QStringLiteral("../../../schemas/assets")),
        QDir(appDir).filePath(QStringLiteral("schemas/assets")),
        QDir(appDir).filePath(QStringLiteral("../schemas/assets")),
        QDir(appDir).filePath(QStringLiteral("../../schemas/assets")),
    };
    QString schemaDir;
    for (const auto& c : schemaCandidates) {
        if (QFile::exists(QDir(c).filePath(QStringLiteral("component.schema.json")))) {
            schemaDir = c;
            break;
        }
    }

    // 读取单条定义：先做完整性（sha256）+ 契约（schema）校验，再解析为只读投影。
    // 任一校验失败则跳过该条目（满足 ADR-HY-012 的完整性 / 契约硬要求）。
    auto readValidated = [&dir, &expectedSha256, &schemaDir](const QString& relativePath, const QString& kind) -> QJsonObject {
        const QString abs = dir.filePath(relativePath);
        QFile f(abs);
        if (!f.open(QIODevice::ReadOnly)) {
            qWarning() << "[AssetPackage] 无法打开定义文件，跳过:" << abs;
            return {};
        }
        const QByteArray raw = f.readAll();

        const QString actual = QString::fromLatin1(
            QCryptographicHash::hash(raw, QCryptographicHash::Sha256).toHex()).toLower();
        const auto it = expectedSha256.constFind(relativePath);
        if (it != expectedSha256.constEnd() && it.value() != actual) {
            qWarning() << "[AssetPackage] sha256 校验失败，跳过:" << relativePath;
            return {};
        }

        if (!schemaDir.isEmpty()) {
            const QString schemaPath = QDir(schemaDir).filePath(kind + QStringLiteral(".schema.json"));
            const auto [ok, errs] = huayan::foundation::schema::validateJsonAgainstSchema(
                schemaPath.toStdString(),
                std::string_view(reinterpret_cast<const char*>(raw.constData()),
                                 static_cast<size_t>(raw.size())));
            if (!ok) {
                qWarning() << "[AssetPackage] schema 校验失败，跳过:" << relativePath
                           << QString::fromStdString(errs.empty() ? std::string{} : errs.front());
                return {};
            }
        }

        const QJsonDocument d = QJsonDocument::fromJson(raw);
        return d.isObject() ? d.object() : QJsonObject{};
    };

    DesignerAssetCatalogSnapshot snapshot;

    for (const auto& v : catalog.value(QStringLiteral("components")).toArray()) {
        const QJsonObject o = readValidated(v.toString(), QStringLiteral("component"));
        if (o.isEmpty()) {
            continue;
        }
        const QJsonObject sz = o.value(QStringLiteral("defaultSize")).toObject();
        std::vector<DesignerComponentBindingModel> bindingModels;
        for (const auto& bm : o.value(QStringLiteral("bindingModels")).toArray()) {
            const QJsonObject b = bm.toObject();
            const QString src = b.value(QStringLiteral("sourceRef")).toString();
            const QString tgt = b.value(QStringLiteral("targetProperty")).toString();
            if (!src.isEmpty() && !tgt.isEmpty()) {
                bindingModels.push_back(
                    DesignerComponentBindingModel{src.toStdString(), tgt.toStdString()});
            }
        }

        std::optional<std::vector<std::string>> bindablePropertyIds;
        const auto properties = o.value(QStringLiteral("bindableProperties"));
        if (properties.isArray()) {
            bindablePropertyIds.emplace();
            for (const auto& pv : properties.toArray()) {
                const auto id = pv.toObject().value(QStringLiteral("id")).toString();
                if (id.isEmpty()) { bindablePropertyIds.reset(); break; }
                bindablePropertyIds->push_back(id.toStdString());
            }
        }
        snapshot.components.push_back(DesignerComponentCatalogItem{
            .id = o.value(QStringLiteral("id")).toString().toStdString(),
            .version = o.value(QStringLiteral("version")).toString().toStdString(),
            .type = o.value(QStringLiteral("type")).toString().toStdString(),
            .name = o.value(QStringLiteral("name")).toString().toStdString(),
            .category = o.value(QStringLiteral("category")).toString().toStdString(),
            .description = o.value(QStringLiteral("description")).toString().toStdString(),
            .designerEntryUri = o.value(QStringLiteral("designerEntryUri")).toString().toStdString(),
            .runtimeEntryUri = o.value(QStringLiteral("runtimeEntryUri")).toString().toStdString(),
            .defaultWidth = sz.value(QStringLiteral("width")).toInt(160),
            .defaultHeight = sz.value(QStringLiteral("height")).toInt(100),
            .bindingModels = std::move(bindingModels),
            .bindablePropertyIds = std::move(bindablePropertyIds),
        });
    }

    for (const auto& v : catalog.value(QStringLiteral("kits")).toArray()) {
        const QJsonObject o = readValidated(v.toString(), QStringLiteral("kit"));
        if (o.isEmpty()) {
            continue;
        }
        DesignerKitCatalogItem kit;
        kit.id = o.value(QStringLiteral("id")).toString().toStdString();
        kit.name = o.value(QStringLiteral("name")).toString().toStdString();
        kit.version = o.value(QStringLiteral("version")).toString().toStdString();
        kit.industry = o.value(QStringLiteral("industry")).toString().toStdString();
        kit.scenario = o.value(QStringLiteral("scenario")).toString().toStdString();
        kit.description = o.value(QStringLiteral("description")).toString().toStdString();
        for (const auto& c : o.value(QStringLiteral("components")).toArray()) {
            const QJsonObject co = c.toObject();
            const QString cid = co.value(QStringLiteral("id")).toString();
            if (!cid.isEmpty()) {
                kit.componentIds.push_back(cid.toStdString());
                kit.componentVersions.push_back(
                    co.value(QStringLiteral("version")).toString().toStdString());
            }
        }
        for (const auto& t : o.value(QStringLiteral("tagTemplates")).toArray()) {
            const QJsonObject to = t.toObject();
            const QString tid = to.value(QStringLiteral("id")).toString();
            if (!tid.isEmpty()) {
                kit.tagTemplates.push_back(DesignerKitTagTemplate{
                    tid.toStdString(),
                    to.value(QStringLiteral("name")).toString().toStdString(),
                    to.value(QStringLiteral("dataType")).toString().toStdString(),
                    to.value(QStringLiteral("unit")).toString().toStdString()});
            }
        }
        for (const auto& a : o.value(QStringLiteral("alarmRules")).toArray()) {
            const QString v = a.toString();
            if (!v.isEmpty()) kit.alarmRules.push_back(v.toStdString());
        }
        for (const auto& t : o.value(QStringLiteral("trendConfigs")).toArray()) {
            const QString v = t.toString();
            if (!v.isEmpty()) kit.trendConfigs.push_back(v.toStdString());
        }
        snapshot.kits.push_back(std::move(kit));
    }

    for (const auto& v : catalog.value(QStringLiteral("templates")).toArray()) {
        const QJsonObject o = readValidated(v.toString(), QStringLiteral("template"));
        if (o.isEmpty()) {
            continue;
        }
        const QJsonObject res = o.value(QStringLiteral("resolution")).toObject();

        // key：优先用 JSON 显式字段，否则由 id 推导（去 "template." 前缀，'.' -> '-'）。
        QString tplKey = o.value(QStringLiteral("key")).toString();
        if (tplKey.isEmpty()) {
            tplKey = o.value(QStringLiteral("id")).toString();
            if (tplKey.startsWith(QStringLiteral("template."))) {
                tplKey = tplKey.mid(9);
            }
            tplKey.replace(QStringLiteral("."), QStringLiteral("-"));
        }
        std::vector<std::string> requiredKits;
        for (const auto& rk : o.value(QStringLiteral("requiredKits")).toArray()) {
            const QString kid = rk.toObject().value(QStringLiteral("id")).toString();
            if (!kid.isEmpty()) {
                requiredKits.push_back(kid.toStdString());
            }
        }

        snapshot.templates.push_back(DesignerTemplateCatalogItem{
            .id = o.value(QStringLiteral("id")).toString().toStdString(),
            .name = o.value(QStringLiteral("name")).toString().toStdString(),
            .industry = o.value(QStringLiteral("industry")).toString().toStdString(),
            .scenario = o.value(QStringLiteral("scenario")).toString().toStdString(),
            .description = o.value(QStringLiteral("description")).toString().toStdString(),
            .kind = o.value(QStringLiteral("kind")).toString().toStdString(),
            .width = res.value(QStringLiteral("width")).toInt(1920),
            .height = res.value(QStringLiteral("height")).toInt(1080),
            .key = tplKey.toStdString(),
            .requiredKits = std::move(requiredKits),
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
