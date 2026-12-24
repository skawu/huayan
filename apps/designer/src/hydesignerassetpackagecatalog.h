#pragma once

#include <huayan/application/assets/DesignerAssetCatalog.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QHash>
#include <QSet>

#include <huayan/foundation/schema/SchemaValidator.h>

#include <QDebug>
#include <QStringList>
#include <filesystem>
#include <optional>

// Qt filesystem/JSON projection belongs to the Designer adapter. The
// application catalog remains standard C++ and has no Qt dependency.
namespace huayan::designer::assets {

using huayan::application::assets::DesignerAssetCatalogSnapshot;
using huayan::application::assets::DesignerComponentCatalogItem;
using huayan::application::assets::DesignerComponentBindingModel;
using huayan::application::assets::DesignerKitCatalogItem;
using huayan::application::assets::DesignerKitTagTemplate;
using huayan::application::assets::DesignerTemplateCatalogItem;

// 从磁盘上的工业资产包（ADR-HY-012 的 builtin-asset-package：catalog.json +
// components/、kits/、templates/ 下的定义 JSON）离线解析出只读目录投影。
// 仅由 C++ 侧调用一次；QML 只消费返回的快照，不读磁盘、不解析深层 JSON、
// 不建立第二目录（满足 ADR-HY-012 §8 / §兼容要求 5）。
// 包目录缺失或 manifest 无效时返回 std::nullopt；存在无效安装包时不得以 bootstrap 冒充已验证资产。
[[nodiscard]] inline std::optional<DesignerAssetCatalogSnapshot> makeDesignerAssetCatalogSnapshotFromPackage(const QString& packageDir)
{
    const QDir dir(packageDir);
    QFile catalogFile(dir.filePath(QStringLiteral("catalog.json")));
    if (!catalogFile.exists() || !catalogFile.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }
    const QByteArray catalogBytes = catalogFile.readAll();
    if (catalogFile.error() != QFileDevice::NoError)
        return std::nullopt;
    const QJsonDocument catalogDoc = QJsonDocument::fromJson(catalogBytes);
    if (!catalogDoc.isObject()) {
        return std::nullopt;
    }
    const QJsonObject catalog = catalogDoc.object();

    // 完整性基准：catalog.resources[].sha256 作为每个定义文件的预期摘要（ADR-HY-012 §兼容要求）。
    struct ResourceExpectation {
        QString sha256;
        QString kind;
        qint64 bytes;
    };
    QHash<QString, ResourceExpectation> resources;
    for (const auto& r : catalog.value(QStringLiteral("resources")).toArray()) {
        const QJsonObject o = r.toObject();
        const QString p = o.value(QStringLiteral("path")).toString();
        const QString h = o.value(QStringLiteral("sha256")).toString().toLower();
        const QString kind = o.value(QStringLiteral("kind")).toString();
        const qint64 bytes = o.value(QStringLiteral("bytes")).toInteger(-1);
        if (p.isEmpty() || h.size() != 64 || kind.isEmpty() || bytes < 0 || resources.contains(p)) {
            qWarning() << "[AssetPackage] 资源清单缺失、无效或重复:" << p;
            return std::nullopt;
        }
        resources.insert(p, ResourceExpectation{h, kind, bytes});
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

    if (schemaDir.isEmpty()) {
        qWarning() << "[AssetPackage] 缺少资产 Schema，拒绝加载:" << packageDir;
        return std::nullopt;
    }
    const QString canonicalRoot = dir.canonicalPath();
    if (canonicalRoot.isEmpty()) {
        return std::nullopt;
    }
    const QString rootPrefix = canonicalRoot.endsWith(u'/') ? canonicalRoot : canonicalRoot + u'/';

    // 读取单条定义：登记身份、路径、字节数、摘要、Schema 均须通过。
    // 保留既有按条目跳过策略，不以缺失校验条件作为成功。
    auto readValidated = [&dir, &resources, &schemaDir, &rootPrefix](const QString& relativePath, const QString& kind) -> QJsonObject {
        const auto it = resources.constFind(relativePath);
        if (it == resources.constEnd() || it->kind != kind
            || relativePath.isEmpty() || QDir::isAbsolutePath(relativePath)
            || QDir::cleanPath(relativePath) != relativePath
            || relativePath == QStringLiteral("..") || relativePath.startsWith(QStringLiteral("../"))
            || relativePath.contains(u'\\')) {
            qWarning() << "[AssetPackage] 未登记、类型不符或非法资源路径，跳过:" << relativePath;
            return {};
        }
        const QString abs = QFileInfo(dir.filePath(relativePath)).canonicalFilePath();
        if (abs.isEmpty() || !abs.startsWith(rootPrefix)) {
            qWarning() << "[AssetPackage] 资源不存在或超出包根目录，跳过:" << relativePath;
            return {};
        }
        QFile f(abs);
        if (!f.open(QIODevice::ReadOnly)) {
            qWarning() << "[AssetPackage] 无法打开定义文件，跳过:" << abs;
            return {};
        }
        const QByteArray raw = f.readAll();
        if (f.error() != QFileDevice::NoError)
            return {};

        const QString actual = QString::fromLatin1(
            QCryptographicHash::hash(raw, QCryptographicHash::Sha256).toHex()).toLower();
        if (it->sha256 != actual || it->bytes != raw.size()) {
            qWarning() << "[AssetPackage] 字节数或 sha256 校验失败，跳过:" << relativePath;
            return {};
        }

        {
            const QString schemaPath = QDir(schemaDir).filePath(kind + QStringLiteral(".schema.json"));
            const auto [ok, errs] = huayan::foundation::schema::validateJsonAgainstSchema(
                std::filesystem::path(schemaPath.toStdU16String()),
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
    QSet<QString> componentIds, kitIds, templateIds;
    const auto uniqueIdentity = [](QSet<QString>& ids, const QJsonObject& o) {
        const auto id = o.value(QStringLiteral("id")).toString();
        if (id.isEmpty() || ids.contains(id)) {
            qWarning() << "[AssetPackage] 重复或空资产身份:" << id;
            return false;
        }
        ids.insert(id);
        return true;
    };

    for (const auto& v : catalog.value(QStringLiteral("components")).toArray()) {
        const QJsonObject o = readValidated(v.toString(), QStringLiteral("component"));
        if (o.isEmpty()) {
            continue;
        }
        if (!uniqueIdentity(componentIds, o))
            return std::nullopt;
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
            .contentSha256 = resources.value(v.toString()).sha256.toStdString(),
            .verifiedDefinitionJson = QJsonDocument(o).toJson(QJsonDocument::Compact).toStdString(),
        });
    }

    for (const auto& v : catalog.value(QStringLiteral("kits")).toArray()) {
        const QJsonObject o = readValidated(v.toString(), QStringLiteral("kit"));
        if (o.isEmpty()) {
            continue;
        }
        if (!uniqueIdentity(kitIds, o))
            return std::nullopt;
        DesignerKitCatalogItem kit;
        kit.id = o.value(QStringLiteral("id")).toString().toStdString();
        kit.name = o.value(QStringLiteral("name")).toString().toStdString();
        kit.version = o.value(QStringLiteral("version")).toString().toStdString();
        kit.contentSha256 = resources.value(v.toString()).sha256.toStdString();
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
        if (!uniqueIdentity(templateIds, o))
            return std::nullopt;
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
            .version = o.value(QStringLiteral("version")).toString().toStdString(),
            .contentSha256 = resources.value(v.toString()).sha256.toStdString(),
        });
    }

    return snapshot;
}

}  // namespace huayan::designer::assets
