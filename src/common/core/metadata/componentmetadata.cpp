#include "componentmetadata.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>

namespace {
ComponentMetadata makeComponentMetadata(
    const QString &type,
    const QString &title,
    const QString &category,
    const QString &designerGroup,
    const QString &runtimeEntry,
    const QVariantMap &defaultProperties,
    const QVariantMap &editableProperties,
    const QVariantMap &bindableProperties,
    const QVariantMap &actions)
{
    ComponentMetadata metadata;
    metadata.type = type;
    metadata.title = title;
    metadata.category = category;
    metadata.designerGroup = designerGroup;
    metadata.runtimeEntry = runtimeEntry;
    metadata.defaultProperties = defaultProperties;
    metadata.editableProperties = editableProperties;
    metadata.bindableProperties = bindableProperties;
    metadata.actions = actions;
    return metadata;
}
}

QJsonObject ComponentMetadata::toJson() const
{
    QJsonObject json;
    json["type"] = type;
    json["title"] = title;
    json["category"] = category;
    json["designerGroup"] = designerGroup;
    json["runtimeEntry"] = runtimeEntry;
    json["designerEntryUri"] = designerEntryUri;
    json["defaultProperties"] = QJsonObject::fromVariantMap(defaultProperties);
    json["editableProperties"] = QJsonObject::fromVariantMap(editableProperties);
    json["bindableProperties"] = QJsonObject::fromVariantMap(bindableProperties);
    json["actions"] = QJsonObject::fromVariantMap(actions);
    json["propertySchema"] = QJsonArray::fromVariantList(propertySchema);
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
    metadata.designerEntryUri = json.value("designerEntryUri").toString();
    metadata.defaultProperties = json.value("defaultProperties").toObject().toVariantMap();
    metadata.editableProperties = json.value("editableProperties").toObject().toVariantMap();
    metadata.bindableProperties = json.value("bindableProperties").toObject().toVariantMap();
    metadata.actions = json.value("actions").toObject().toVariantMap();
    metadata.propertySchema = json.value("propertySchema").toArray().toVariantList();
    return metadata;
}

ComponentMetadata ComponentMetadata::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}

ComponentMetadata ComponentMetadata::fromComponentJson(const QJsonObject &json)
{
    ComponentMetadata metadata;
    metadata.type = json.value(QStringLiteral("type")).toString();
    metadata.title = json.value(QStringLiteral("name")).toString();
    metadata.category = json.value(QStringLiteral("category")).toString();
    metadata.designerGroup = json.value(QStringLiteral("category")).toString();

    QString runtimeEntry = json.value(QStringLiteral("runtimeEntryUri")).toString();
    if (runtimeEntry.startsWith(QStringLiteral("qrc:/"))) {
        runtimeEntry = runtimeEntry.mid(5);
    }
    metadata.runtimeEntry = runtimeEntry;

    QString designerEntry = json.value(QStringLiteral("designerEntryUri")).toString();
    if (designerEntry.startsWith(QStringLiteral("qrc:/"))) {
        designerEntry = designerEntry.mid(5);
    }
    metadata.designerEntryUri = designerEntry;

    // #1177 组态编辑：保留 catalog 里的中文名称/默认值/单位，供检查器生成真实属性控件。
    // 既有 editableProperties/bindableProperties/defaultProperties 契约不变（仍是 id→valueType / id→值）。
    auto appendSchema = [&metadata](const QJsonArray &arr, const QString &kind) {
        for (const auto &entry : arr) {
            const QJsonObject o = entry.toObject();
            const QString id = o.value(QStringLiteral("id")).toString();
            if (id.isEmpty()) {
                continue;
            }
            QVariantMap desc;
            desc.insert(QStringLiteral("id"), id);
            desc.insert(QStringLiteral("name"), o.value(QStringLiteral("name")).toString());
            desc.insert(QStringLiteral("valueType"), o.value(QStringLiteral("valueType")).toString());
            desc.insert(QStringLiteral("unit"), o.value(QStringLiteral("unit")).toString());
            desc.insert(QStringLiteral("kind"), kind);
            if (o.contains(QStringLiteral("defaultValue"))) {
                desc.insert(QStringLiteral("defaultValue"), o.value(QStringLiteral("defaultValue")).toVariant());
            }
            if ((metadata.type == QStringLiteral("IndustrialMetricReadout") || metadata.type == QStringLiteral("IndustrialStateBadge"))
                && id == QStringLiteral("appearancePalette")) {
                desc.insert(QStringLiteral("options"), o.value(QStringLiteral("options")).toArray().toVariantList());
            }
            metadata.propertySchema.append(desc);
        }
    };

    const QJsonArray editable = json.value(QStringLiteral("editableProperties")).toArray();
    for (const auto &e : editable) {
        const QJsonObject o = e.toObject();
        const QString id = o.value(QStringLiteral("id")).toString();
        if (id.isEmpty()) {
            continue;
        }
        metadata.editableProperties.insert(id, o.value(QStringLiteral("valueType")).toString());
        if (o.contains(QStringLiteral("defaultValue"))) {
            metadata.defaultProperties.insert(id, o.value(QStringLiteral("defaultValue")).toVariant());
        }
    }
    appendSchema(editable, QStringLiteral("editable"));

    const QJsonArray bindable = json.value(QStringLiteral("bindableProperties")).toArray();
    for (const auto &b : bindable) {
        const QJsonObject o = b.toObject();
        const QString id = o.value(QStringLiteral("id")).toString();
        if (id.isEmpty()) {
            continue;
        }
        metadata.bindableProperties.insert(id, o.value(QStringLiteral("valueType")).toString());
    }
    appendSchema(bindable, QStringLiteral("bindable"));

    const QJsonArray actions = json.value(QStringLiteral("actions")).toArray();
    for (const auto &a : actions) {
        const QJsonObject o = a.toObject();
        const QString id = o.value(QStringLiteral("id")).toString();
        if (id.isEmpty()) {
            continue;
        }
        QVariantMap action;
        action.insert(QStringLiteral("name"), o.value(QStringLiteral("name")).toString());
        action.insert(QStringLiteral("permission"), o.value(QStringLiteral("permission")).toString());
        metadata.actions.insert(id, action);
    }

    return metadata;
}

namespace {
QStringList assetCatalogCandidates()
{
    QStringList candidates;
    // 1) 编译进资源的目录（推荐、最可靠）
    candidates.append(QStringLiteral("qrc:/assets/primitives/industrial-assets"));
    // 2) 环境变量覆盖（调试/部署自定义）
    const QString envDir = qEnvironmentVariable("HUAYAN_ASSET_CATALOG_DIR");
    if (!envDir.isEmpty()) {
        candidates.append(envDir);
    }
    // 3) 文件系统候选（源树或安装目录相对路径）
    const QString appDir = QCoreApplication::applicationDirPath();
    candidates.append(QDir(appDir).filePath(QStringLiteral("assets/primitives/industrial-assets")));
    candidates.append(QDir(appDir).filePath(QStringLiteral("../assets/primitives/industrial-assets")));
    candidates.append(QDir(appDir).filePath(QStringLiteral("../../assets/primitives/industrial-assets")));
    candidates.append(QDir(appDir).filePath(QStringLiteral("../../../assets/primitives/industrial-assets")));
    return candidates;
}
}

void ComponentMetadataRegistry::loadBuiltinAssetCatalog()
{
    ComponentMetadataRegistry &registry = ComponentMetadataRegistry::builtins();
    const QString bundledModernDir = QStringLiteral(":/assets/primitives/industrial-assets");
    // QFile resource paths use :/, not the qrc: URL scheme. Only this added pass
    // registers the new typed assets; the original legacy search stays unchanged.
    QStringList candidates{bundledModernDir};
    candidates.append(assetCatalogCandidates());
    for (const QString &dir : candidates) {
        const bool modernOnly = dir == bundledModernDir;
        QFile catalogFile(QDir(dir).filePath(QStringLiteral("catalog.json")));
        if (!catalogFile.exists() || !catalogFile.open(QIODevice::ReadOnly)) {
            continue;
        }
        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(catalogFile.readAll(), &err);
        if (err.error != QJsonParseError::NoError) {
            qWarning() << "[AssetCatalog] catalog 解析失败:" << err.errorString();
            continue;
        }
        const QJsonArray comps = doc.object().value(QStringLiteral("components")).toArray();
        int registered = 0;
        for (const auto &v : comps) {
            QFile f(QDir(dir).filePath(v.toString()));
            if (!f.open(QIODevice::ReadOnly)) {
                continue;
            }
            QJsonParseError e2;
            const QByteArray raw = f.readAll();
            const QJsonDocument d = QJsonDocument::fromJson(raw, &e2);
            if (e2.error != QJsonParseError::NoError) {
                continue;
            }
            const QJsonObject def = d.object();
            const QString type = def.value(QStringLiteral("type")).toString();
            const QString id = def.value(QStringLiteral("id")).toString();
            const bool readout = type == QStringLiteral("IndustrialMetricReadout") || id == QStringLiteral("component.industrial.metric-readout");
            const bool badge = type == QStringLiteral("IndustrialStateBadge") || id == QStringLiteral("component.industrial.state-badge");
            if (modernOnly != (readout || badge)) continue;
            if (readout || badge) {
                // New read-only renderers are admitted only through immutable bundled QRC metadata.
                // Keep old registrations and their legacy search behavior exactly unchanged.
                const QString expectedType = readout ? QStringLiteral("IndustrialMetricReadout") : QStringLiteral("IndustrialStateBadge");
                const QString expectedId = readout ? QStringLiteral("component.industrial.metric-readout") : QStringLiteral("component.industrial.state-badge");
                const QString expectedPath = readout ? QStringLiteral("components/component.industrial-metric-readout.json") : QStringLiteral("components/component.industrial-state-badge.json");
                const QString expectedRuntime = readout ? QStringLiteral("qrc:/apps/common/qml/components/display/HyIndustrialMetricReadout.qml") : QStringLiteral("qrc:/apps/common/qml/components/status/HyIndustrialStateBadge.qml");
                const QString expectedDesigner = readout ? QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricReadoutPreview.qml") : QStringLiteral("qrc:/huayan/designer/components/HyIndustrialStateBadgePreview.qml");
                const auto resources = doc.object().value(QStringLiteral("resources")).toArray();
                int matches = 0;
                bool verified = false;
                for (const auto &resource : resources) {
                    const auto entry = resource.toObject();
                    if (entry.value(QStringLiteral("path")).toString() != expectedPath) continue;
                    ++matches;
                    verified = entry.value(QStringLiteral("kind")).toString() == QStringLiteral("component")
                        && entry.value(QStringLiteral("bytes")).toInteger(-1) == raw.size()
                        && entry.value(QStringLiteral("sha256")).toString().toLatin1() == QCryptographicHash::hash(raw, QCryptographicHash::Sha256).toHex();
                }
                if (!modernOnly || readout == badge
                    || type != expectedType || id != expectedId || v.toString() != expectedPath
                    || def.value(QStringLiteral("version")).toString() != QStringLiteral("0.1.0")
                    || def.value(QStringLiteral("runtimeEntryUri")).toString() != expectedRuntime
                    || def.value(QStringLiteral("designerEntryUri")).toString() != expectedDesigner
                    || matches != 1 || !verified) {
                    qWarning() << "[AssetCatalog] 新工业表现图元可信身份校验拒绝:" << type;
                    continue;
                }
            }
            const ComponentMetadata meta = ComponentMetadata::fromComponentJson(def);
            if (!meta.type.isEmpty()) {
                registry.registerMetadata(meta);
                ++registered;
            }
        }
        if (registered > 0) {
            qInfo() << "[AssetCatalog] 已从 JSON 资产目录加载" << registered
                    << "个组件:" << dir;
            if (!modernOnly) return;
        }
    }
    qInfo() << "[AssetCatalog] 未发现 JSON 组件目录，仅使用 C++ 内置注册。";
}

ComponentMetadataRegistry &ComponentMetadataRegistry::builtins()
{
    static ComponentMetadataRegistry registry;
    return registry;
}

ComponentMetadataRegistry::ComponentMetadataRegistry()
{
    registerBuiltins();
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

QVariantList ComponentMetadataRegistry::allMetadata() const
{
    QVariantList result;
    for (auto it = m_metadata.cbegin(); it != m_metadata.cend(); ++it) {
        result.append(it.value().toVariantMap());
    }
    return result;
}

void ComponentMetadataRegistry::registerBuiltins()
{
    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialConveyorSegment"),
        QStringLiteral("工业输送段"),
        QStringLiteral("Main Conveyor"),
        QStringLiteral("P0 Process"),
        QStringLiteral("runtime/qml/components/process/HyIndustrialConveyorSegment.qml"),
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("CV-01")},
            {QStringLiteral("active"), true}
        },
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("string")},
            {QStringLiteral("active"), QStringLiteral("bool")}
        },
        QVariantMap{
            {QStringLiteral("active"), QStringLiteral("tag")},
            {QStringLiteral("speed"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openDetail"), QStringLiteral("page")},
            {QStringLiteral("toggleRoute"), QStringLiteral("command")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialEquipmentBlock"),
        QStringLiteral("工业设备块"),
        QStringLiteral("Crusher Unit"),
        QStringLiteral("P0 Process"),
        QStringLiteral("runtime/qml/components/process/HyIndustrialEquipmentBlock.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("CR-01")},
            {QStringLiteral("statusText"), QStringLiteral("Running")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("statusText"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("statusText"), QStringLiteral("tag")},
            {QStringLiteral("load"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("ackAlarm"), QStringLiteral("command")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialSiloUnit"),
        QStringLiteral("工业筒仓单元"),
        QStringLiteral("Storage Bin"),
        QStringLiteral("P0 Process"),
        QStringLiteral("runtime/qml/components/process/HyIndustrialSiloUnit.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Silo A")},
            {QStringLiteral("levelText"), QStringLiteral("68%")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("levelText"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("levelText"), QStringLiteral("tag")},
            {QStringLiteral("routeState"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("switchRoute"), QStringLiteral("command")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialVideoTile"),
        QStringLiteral("工业视频卡片"),
        QStringLiteral("视频/监控"),
        QStringLiteral("P0 Video"),
        QStringLiteral("runtime/qml/components/video/HyIndustrialVideoTile.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Feed 01")},
            {QStringLiteral("state"), QStringLiteral("online")},
            {QStringLiteral("statusText"), QStringLiteral("Online")},
            {QStringLiteral("footerText"), QStringLiteral("Field watch active")},
            {QStringLiteral("alarmCount"), 0},
            {QStringLiteral("hasSignal"), true}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("state"), QStringLiteral("choice:online|alarm|offline")},
            {QStringLiteral("statusText"), QStringLiteral("string")},
            {QStringLiteral("footerText"), QStringLiteral("string")},
            {QStringLiteral("alarmCount"), QStringLiteral("int")},
            {QStringLiteral("hasSignal"), QStringLiteral("bool")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("state"), QStringLiteral("tag")},
            {QStringLiteral("statusText"), QStringLiteral("tag")},
            {QStringLiteral("footerText"), QStringLiteral("string")},
            {QStringLiteral("alarmCount"), QStringLiteral("tag")},
            {QStringLiteral("hasSignal"), QStringLiteral("bool")},
            {QStringLiteral("visible"), QStringLiteral("bool")},
            {QStringLiteral("latency"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openCamera"), QVariantMap{
                {QStringLiteral("type"), QStringLiteral("switchPage")},
                {QStringLiteral("pageId"), QStringLiteral("video-p0-page")}
            }},
            {QStringLiteral("toggleFullscreen"), QVariantMap{
                {QStringLiteral("type"), QStringLiteral("setProperty")},
                {QStringLiteral("property"), QStringLiteral("visible")}
            }}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialMetricCard"),
        QStringLiteral("工业指标卡"),
        QStringLiteral("数据展示"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/qml/components/common/HyMetricCard.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Throughput")},
            {QStringLiteral("value"), QStringLiteral("820")},
            {QStringLiteral("unit"), QStringLiteral("t/h")},
            {QStringLiteral("status"), QStringLiteral("normal")},
            {QStringLiteral("trend"), QStringLiteral("stable")},
            {QStringLiteral("emphasis"), false}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("value"), QStringLiteral("string")},
            {QStringLiteral("unit"), QStringLiteral("string")},
            {QStringLiteral("status"), QStringLiteral("choice:normal|warning|alarm")},
            {QStringLiteral("trend"), QStringLiteral("string")},
            {QStringLiteral("emphasis"), QStringLiteral("bool")}
        },
        QVariantMap{
            {QStringLiteral("value"), QStringLiteral("tag")},
            {QStringLiteral("status"), QStringLiteral("tag")},
            {QStringLiteral("trend"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openTrend"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialAlarmTable"),
        QStringLiteral("工业告警表"),
        QStringLiteral("告警/列表"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/qml/components/common/HyAlarmTable.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Alarm Verification")},
            {QStringLiteral("rows"), QVariantList{}}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("rows"), QStringLiteral("array")}
        },
        QVariantMap{
            {QStringLiteral("rows"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("ackSelected"), QVariantMap{
                {QStringLiteral("type"), QStringLiteral("writeTag")}
            }},
            {QStringLiteral("openAlarmPanel"), QVariantMap{
                {QStringLiteral("type"), QStringLiteral("switchPage")},
                {QStringLiteral("pageId"), QStringLiteral("overview-p0-page")}
            }}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialFlowConnector"),
        QStringLiteral("工业流程连接段"),
        QStringLiteral("Transfer Chute"),
        QStringLiteral("P0 Process"),
        QStringLiteral("runtime/qml/components/process/HyIndustrialFlowConnector.qml"),
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("CH-01")},
            {QStringLiteral("active"), true}
        },
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("string")},
            {QStringLiteral("active"), QStringLiteral("bool")}
        },
        QVariantMap{
            {QStringLiteral("active"), QStringLiteral("tag")},
            {QStringLiteral("flowState"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("switchRoute"), QStringLiteral("command")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialStatusCard"),
        QStringLiteral("工业状态卡"),
        QStringLiteral("状态反馈"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/qml/components/common/HyStatusCard.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Area Health")},
            {QStringLiteral("value"), QStringLiteral("Healthy")},
            {QStringLiteral("status"), QStringLiteral("Healthy")},
            {QStringLiteral("subtitle"), QStringLiteral("Mainline stable")},
            {QStringLiteral("severity"), QStringLiteral("normal")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("value"), QStringLiteral("string")},
            {QStringLiteral("status"), QStringLiteral("string")},
            {QStringLiteral("subtitle"), QStringLiteral("string")},
            {QStringLiteral("severity"), QStringLiteral("choice:normal|warning|alarm")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("value"), QStringLiteral("tag")},
            {QStringLiteral("status"), QStringLiteral("tag")},
            {QStringLiteral("subtitle"), QStringLiteral("string")},
            {QStringLiteral("severity"), QStringLiteral("tag")},
            {QStringLiteral("visible"), QStringLiteral("bool")},
            {QStringLiteral("healthScore"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openDetail"), QVariantMap{
                {QStringLiteral("type"), QStringLiteral("switchPage")},
                {QStringLiteral("pageId"), QStringLiteral("overview-p0-page")}
            }}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialSummaryStrip"),
        QStringLiteral("工业摘要信息带"),
        QStringLiteral("数据展示"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/qml/components/common/HySummaryStrip.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Operations Summary")},
            {QStringLiteral("items"), QVariantList{}},
            {QStringLiteral("blockSpacing"), 16.0}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("items"), QStringLiteral("array")},
            {QStringLiteral("blockSpacing"), QStringLiteral("double")}
        },
        QVariantMap{
            {QStringLiteral("items"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openSummary"), QVariantMap{
                {QStringLiteral("type"), QStringLiteral("switchPage")},
                {QStringLiteral("pageId"), QStringLiteral("overview-p0-page")}
            }}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialActionEntry"),
        QStringLiteral("操作入口"),
        QStringLiteral("操作入口"),
        QStringLiteral("V1 Common"),
        QStringLiteral("apps/runtime/qml/components/common/HyActionEntry.qml"),
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("执行确认")},
            {QStringLiteral("hint"), QStringLiteral("点击触发动作")},
            {QStringLiteral("statusText"), QStringLiteral("ready")},
            {QStringLiteral("actionId"), QStringLiteral("action-confirm")},
            {QStringLiteral("actionName"), QStringLiteral("confirm")},
            {QStringLiteral("disabled"), false}
        },
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("string")},
            {QStringLiteral("hint"), QStringLiteral("string")},
            {QStringLiteral("statusText"), QStringLiteral("string")},
            {QStringLiteral("actionId"), QStringLiteral("string")},
            {QStringLiteral("actionName"), QStringLiteral("string")},
            {QStringLiteral("disabled"), QStringLiteral("bool")}
        },
        QVariantMap{
            {QStringLiteral("statusText"), QStringLiteral("tag")},
            {QStringLiteral("disabled"), QStringLiteral("bool")}
        },
        QVariantMap{
            {QStringLiteral("actionTriggered"), QVariantMap{
                {QStringLiteral("type"), QStringLiteral("writeTag")}
            }}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialLabeledValue"),
        QStringLiteral("字段值对"),
        QStringLiteral("数据展示"),
        QStringLiteral("V1 Common"),
        QStringLiteral("runtime/qml/components/common/HyLabeledValue.qml"),
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("字段")},
            {QStringLiteral("value"), QStringLiteral("--")},
            {QStringLiteral("unit"), QStringLiteral("")},
            {QStringLiteral("status"), QStringLiteral("normal")},
            {QStringLiteral("emphasis"), false}
        },
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("string")},
            {QStringLiteral("value"), QStringLiteral("string")},
            {QStringLiteral("unit"), QStringLiteral("string")},
            {QStringLiteral("status"), QStringLiteral("choice:normal|warning|alarm")},
            {QStringLiteral("emphasis"), QStringLiteral("bool")}
        },
        QVariantMap{
            {QStringLiteral("value"), QStringLiteral("tag")},
            {QStringLiteral("status"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openSource"), QVariantMap{
                {QStringLiteral("type"), QStringLiteral("switchPage")},
                {QStringLiteral("pageId"), QStringLiteral("detail-p0-page")}
            }}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialOverviewSummaryRail"),
        QStringLiteral("总览状态侧栏"),
        QStringLiteral("Status / Alarm Rails"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/qml/components/overview/HyIndustrialOverviewSummaryRail.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("State / Alarm Rail")},
            {QStringLiteral("sideStatusItems"), QVariantList{}},
            {QStringLiteral("alarmRows"), QVariantList{}}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("sideStatusItems"), QStringLiteral("array")},
            {QStringLiteral("alarmRows"), QStringLiteral("array")}
        },
        QVariantMap{
            {QStringLiteral("sideStatusItems"), QStringLiteral("tag")},
            {QStringLiteral("alarmRows"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openAlarmPanel"), QVariantMap{
                {QStringLiteral("type"), QStringLiteral("switchPage")},
                {QStringLiteral("pageId"), QStringLiteral("overview-p0-page")}
            }}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialOverviewBottomSummary"),
        QStringLiteral("总览底部信息带"),
        QStringLiteral("Summary Strip"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/qml/components/overview/HyIndustrialOverviewBottomSummary.qml"),
        QVariantMap{
            {QStringLiteral("summaryItems"), QVariantList{}}
        },
        QVariantMap{
            {QStringLiteral("summaryItems"), QStringLiteral("array")}
        },
        QVariantMap{
            {QStringLiteral("summaryItems"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openDispatch"), QVariantMap{
                {QStringLiteral("type"), QStringLiteral("switchPage")},
                {QStringLiteral("pageId"), QStringLiteral("overview-p0-page")}
            }}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialStatusLight"),
        QStringLiteral("工业状态灯"),
        QStringLiteral("Route Marker"),
        QStringLiteral("P0 Process"),
        QStringLiteral("runtime/qml/components/common/HyStatusLight.qml"),
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("A")},
            {QStringLiteral("state"), QStringLiteral("normal")},
            {QStringLiteral("showLabel"), false}
        },
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("string")},
            {QStringLiteral("state"), QStringLiteral("string")},
            {QStringLiteral("showLabel"), QStringLiteral("bool")}
        },
        QVariantMap{
            {QStringLiteral("state"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("toggleState"), QStringLiteral("command")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialOverviewHeaderSection"),
        QStringLiteral("总览页头部区"),
        QStringLiteral("Overview Header"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/qml/components/overview/HyIndustrialOverviewHeaderSection.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("P0 Central Control Overview")},
            {QStringLiteral("subtitle"), QStringLiteral("Dispatch / storage / field health / alarms")},
            {QStringLiteral("sectionTag"), QStringLiteral("OVERVIEW P0")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("subtitle"), QStringLiteral("string")},
            {QStringLiteral("sectionTag"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("tag")},
            {QStringLiteral("subtitle"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openOverview"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialOverviewKpiBand"),
        QStringLiteral("总览 KPI 带"),
        QStringLiteral("KPI / Summary"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/qml/components/overview/HyIndustrialOverviewKpiBand.qml"),
        QVariantMap{
            {QStringLiteral("cardWidth"), 244},
            {QStringLiteral("cardHeight"), 116},
            {QStringLiteral("cardSpacing"), 16}
        },
        QVariantMap{
            {QStringLiteral("cardWidth"), QStringLiteral("int")},
            {QStringLiteral("cardHeight"), QStringLiteral("int")},
            {QStringLiteral("cardSpacing"), QStringLiteral("int")}
        },
        QVariantMap{
            {QStringLiteral("kpiState"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openKpiPanel"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialOverviewMainRegion"),
        QStringLiteral("总览主监控区"),
        QStringLiteral("Monitoring Blocks"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/qml/components/overview/HyIndustrialOverviewMainRegion.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Main Monitoring Region")},
            {QStringLiteral("subtitle"), QStringLiteral("Whole-plant posture / dispatch center / storage and utility command focus")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("subtitle"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("regionState"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openRegionDetail"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialVideoP0HeaderSection"),
        QStringLiteral("视频联合监控头部区"),
        QStringLiteral("Video Header"),
        QStringLiteral("P0 Video"),
        QStringLiteral("runtime/qml/components/video/HyIndustrialVideoP0HeaderSection.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("JOINT VIDEO COMMAND")},
            {QStringLiteral("subtitle"), QStringLiteral("video wall / alarm verification / operator response / field dispatch coordination")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("subtitle"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openVideoCommand"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialVideoP0JointBand"),
        QStringLiteral("视频联合监控信息带"),
        QStringLiteral("Joint Monitor Strip"),
        QStringLiteral("P0 Video"),
        QStringLiteral("runtime/qml/components/video/HyIndustrialVideoP0JointBand.qml"),
        QVariantMap{
            {QStringLiteral("items"), QVariantList{}}
        },
        QVariantMap{
            {QStringLiteral("items"), QStringLiteral("array")}
        },
        QVariantMap{
            {QStringLiteral("items"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openJointBand"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialVideoP0WallSection"),
        QStringLiteral("视频联合监控主墙区"),
        QStringLiteral("Video Wall"),
        QStringLiteral("P0 Video"),
        QStringLiteral("runtime/qml/components/video/HyIndustrialVideoP0WallSection.qml"),
        QVariantMap{
            {QStringLiteral("tiles"), QVariantList{}}
        },
        QVariantMap{
            {QStringLiteral("tiles"), QStringLiteral("array")}
        },
        QVariantMap{
            {QStringLiteral("tiles"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openWallDetail"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialVideoP0OperationsRail"),
        QStringLiteral("视频联合监控运营侧栏"),
        QStringLiteral("Status / Alarm Rails"),
        QStringLiteral("P0 Video"),
        QStringLiteral("runtime/qml/components/video/HyIndustrialVideoP0OperationsRail.qml"),
        QVariantMap{
            {QStringLiteral("monitorItems"), QVariantList{}},
            {QStringLiteral("eventItems"), QVariantList{}},
            {QStringLiteral("alarmRows"), QVariantList{}}
        },
        QVariantMap{
            {QStringLiteral("monitorItems"), QStringLiteral("array")},
            {QStringLiteral("eventItems"), QStringLiteral("array")},
            {QStringLiteral("alarmRows"), QStringLiteral("array")}
        },
        QVariantMap{
            {QStringLiteral("monitorItems"), QStringLiteral("tag")},
            {QStringLiteral("eventItems"), QStringLiteral("tag")},
            {QStringLiteral("alarmRows"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openOperationsRail"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialTrendPanel"),
        QStringLiteral("工业趋势面板"),
        QStringLiteral("Monitoring Blocks"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/qml/components/common/HyIndustrialTrendPanel.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Throughput Trend")},
            {QStringLiteral("summaryValue"), QStringLiteral("820")},
            {QStringLiteral("summaryLabel"), QStringLiteral("t/h")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("summaryValue"), QStringLiteral("double")},
            {QStringLiteral("summaryLabel"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("summaryValue"), QStringLiteral("number")},
            {QStringLiteral("summaryLabel"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openTrendPanel"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyIndustrialSideStatusPanel"),
        QStringLiteral("工业侧边状态面板"),
        QStringLiteral("Status / Alarm Rails"),
        QStringLiteral("P0 Video"),
        QStringLiteral("runtime/qml/components/common/HyIndustrialSideStatusPanel.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Monitor Status")},
            {QStringLiteral("items"), QVariantList{}}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("items"), QStringLiteral("array")}
        },
        QVariantMap{
            {QStringLiteral("items"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openSideStatus"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("HyPageHeader"),
        QStringLiteral("页面标题栏"),
        QStringLiteral("数据展示"),
        QStringLiteral("V1 Common"),
        QStringLiteral("apps/common/qml/components/display/HyPageHeader.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("页面标题")},
            {QStringLiteral("subtitle"), QStringLiteral("副标题说明")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("subtitle"), QStringLiteral("string")},
            {QStringLiteral("panelColor"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("tag")},
            {QStringLiteral("subtitle"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openHeader"), QStringLiteral("page")}
        }
    ));
}
