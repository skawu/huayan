#include "widgetmetaregistry.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QIODevice>
#include <QJsonParseError>

namespace {
WidgetMeta makeWidgetMeta(
    const QString &type,
    const QString &displayName,
    const QString &category,
    const QString &moduleUri,
    const QString &qmlTypeName,
    qreal width,
    qreal height,
    const QVariantMap &defaultProperties,
    const QVariantMap &propertySchema)
{
    WidgetMeta meta;
    meta.type = type;
    meta.displayName = displayName;
    meta.category = category;
    meta.moduleUri = moduleUri;
    meta.qmlTypeName = qmlTypeName;
    meta.defaultSize = QSizeF(width, height);
    meta.defaultProperties = defaultProperties;
    meta.propertySchema = propertySchema;
    return meta;
}
}

WidgetMetaRegistry &WidgetMetaRegistry::instance()
{
    static WidgetMetaRegistry registry;
    return registry;
}

namespace {
QStringList assetCatalogCandidates()
{
    QStringList candidates;
    candidates.append(QStringLiteral("qrc:/assets/primitives/industrial-assets"));
    const QString envDir = qEnvironmentVariable("HUAYAN_ASSET_CATALOG_DIR");
    if (!envDir.isEmpty()) {
        candidates.append(envDir);
    }
    const QString appDir = QCoreApplication::applicationDirPath();
    candidates.append(QDir(appDir).filePath(QStringLiteral("assets/primitives/industrial-assets")));
    candidates.append(QDir(appDir).filePath(QStringLiteral("../assets/primitives/industrial-assets")));
    candidates.append(QDir(appDir).filePath(QStringLiteral("../../assets/primitives/industrial-assets")));
    candidates.append(QDir(appDir).filePath(QStringLiteral("../../../assets/primitives/industrial-assets")));
    return candidates;
}
}

void WidgetMetaRegistry::loadBuiltinAssetCatalog()
{
    WidgetMetaRegistry &registry = WidgetMetaRegistry::instance();
    for (const QString &dir : assetCatalogCandidates()) {
        QFile catalogFile(QDir(dir).filePath(QStringLiteral("catalog.json")));
        if (!catalogFile.exists() || !catalogFile.open(QIODevice::ReadOnly)) {
            continue;
        }
        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(catalogFile.readAll(), &err);
        if (err.error != QJsonParseError::NoError) {
            qWarning() << "[AssetCatalog] WidgetMeta catalog 解析失败:" << err.errorString();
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
            const QJsonDocument d = QJsonDocument::fromJson(f.readAll(), &e2);
            if (e2.error != QJsonParseError::NoError) {
                continue;
            }
            const QJsonObject json = d.object();
            const QString type = json.value(QStringLiteral("type")).toString();
            if (type.isEmpty()) {
                continue;
            }
            WidgetMeta meta;
            meta.type = type;
            meta.displayName = json.value(QStringLiteral("name")).toString();
            meta.category = json.value(QStringLiteral("category")).toString();
            meta.moduleUri = QString();
            meta.qmlTypeName = QString();
            const QJsonObject sz = json.value(QStringLiteral("defaultSize")).toObject();
            meta.defaultSize = QSizeF(sz.value(QStringLiteral("width")).toDouble(),
                                      sz.value(QStringLiteral("height")).toDouble());
            const QJsonArray editable = json.value(QStringLiteral("editableProperties")).toArray();
            for (const auto &e : editable) {
                const QJsonObject o = e.toObject();
                const QString id = o.value(QStringLiteral("id")).toString();
                if (id.isEmpty()) {
                    continue;
                }
                meta.propertySchema.insert(id, o.value(QStringLiteral("valueType")).toString());
                if (o.contains(QStringLiteral("defaultValue"))) {
                    meta.defaultProperties.insert(id, o.value(QStringLiteral("defaultValue")).toVariant());
                }
            }
            const QJsonArray bindable = json.value(QStringLiteral("bindableProperties")).toArray();
            for (const auto &b : bindable) {
                const QJsonObject o = b.toObject();
                const QString id = o.value(QStringLiteral("id")).toString();
                if (id.isEmpty()) {
                    continue;
                }
                meta.propertySchema.insert(id, o.value(QStringLiteral("valueType")).toString());
            }
            registry.registerWidget(meta);
            ++registered;
        }
        if (registered > 0) {
            qInfo() << "[AssetCatalog] WidgetMeta: 已从 JSON 加载" << registered
                    << "个组件:" << dir;
            return;
        }
    }
    qInfo() << "[AssetCatalog] WidgetMeta: 未发现 JSON 组件目录，仅使用 C++ 内置注册。";
}

WidgetMetaRegistry::WidgetMetaRegistry()
{
    registerBuiltins();
}

bool WidgetMetaRegistry::has(const QString &type) const
{
    return m_registry.contains(type);
}

WidgetMeta WidgetMetaRegistry::meta(const QString &type) const
{
    return m_registry.value(type);
}

QStringList WidgetMetaRegistry::types() const
{
    return m_registry.keys();
}

QVariantList WidgetMetaRegistry::allMeta() const
{
    QVariantList result;
    for (auto it = m_registry.cbegin(); it != m_registry.cend(); ++it) {
        result.append(it.value().toVariantMap());
    }
    return result;
}

void WidgetMetaRegistry::registerWidget(const WidgetMeta &meta)
{
    m_registry.insert(meta.type, meta);
}

void WidgetMetaRegistry::registerBuiltins()
{
    // 数据展示
    registerWidget(makeWidgetMeta(
        QStringLiteral("TextLabel"),
        QStringLiteral("Text Label"),
        QStringLiteral("数据展示"),
        QStringLiteral("BasicComponents"),
        QStringLiteral("TextLabel"),
        200.0,
        40.0,
        QVariantMap{
            {QStringLiteral("labelText"), QStringLiteral("Text Label")},
            {QStringLiteral("valueText"), QStringLiteral("")}
        },
        QVariantMap{
            {QStringLiteral("labelText"), QStringLiteral("string")},
            {QStringLiteral("valueText"), QStringLiteral("string")},
            {QStringLiteral("tagName"), QStringLiteral("string")}
        }
    ));

    registerWidget(makeWidgetMeta(
        QStringLiteral("Gauge"),
        QStringLiteral("Gauge"),
        QStringLiteral("数据展示"),
        QStringLiteral("IndustrialComponents"),
        QStringLiteral("Gauge"),
        200.0,
        200.0,
        QVariantMap{
            {QStringLiteral("value"), 0.0},
            {QStringLiteral("label"), QStringLiteral("Gauge")}
        },
        QVariantMap{
            {QStringLiteral("value"), QStringLiteral("number")},
            {QStringLiteral("label"), QStringLiteral("string")},
            {QStringLiteral("tagName"), QStringLiteral("string")}
        }
    ));

    registerWidget(makeWidgetMeta(
        QStringLiteral("TrendChart"),
        QStringLiteral("Trend Chart"),
        QStringLiteral("数据展示"),
        QStringLiteral("ChartComponents"),
        QStringLiteral("TrendChart"),
        400.0,
        300.0,
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Trend Chart")},
            {QStringLiteral("data"), QVariantList{}}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("data"), QStringLiteral("array")}
        }
    ));

    registerWidget(makeWidgetMeta(
        QStringLiteral("BarChart"),
        QStringLiteral("Bar Chart"),
        QStringLiteral("数据展示"),
        QStringLiteral("ChartComponents"),
        QStringLiteral("BarChart"),
        400.0,
        300.0,
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Bar Chart")},
            {QStringLiteral("values"), QVariantList{0, 0, 0, 0}},
            {QStringLiteral("categories"), QVariantList{}}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("values"), QStringLiteral("array")},
            {QStringLiteral("categories"), QStringLiteral("array")}
        }
    ));

    // 状态反馈
    registerWidget(makeWidgetMeta(
        QStringLiteral("Indicator"),
        QStringLiteral("Indicator"),
        QStringLiteral("状态反馈"),
        QStringLiteral("BasicComponents"),
        QStringLiteral("Indicator"),
        50.0,
        50.0,
        QVariantMap{{QStringLiteral("active"), false}},
        QVariantMap{
            {QStringLiteral("active"), QStringLiteral("bool")},
            {QStringLiteral("tagName"), QStringLiteral("string")}
        }
    ));

    registerWidget(makeWidgetMeta(
        QStringLiteral("IndustrialIndicator"),
        QStringLiteral("Industrial Indicator"),
        QStringLiteral("状态反馈"),
        QStringLiteral("IndustrialComponents"),
        QStringLiteral("IndustrialIndicator"),
        60.0,
        60.0,
        QVariantMap{
            {QStringLiteral("value"), false},
            {QStringLiteral("label"), QStringLiteral("Indicator")}
        },
        QVariantMap{
            {QStringLiteral("value"), QStringLiteral("bool")},
            {QStringLiteral("label"), QStringLiteral("string")}
        }
    ));

    // 操作入口
    registerWidget(makeWidgetMeta(
        QStringLiteral("PushButton"),
        QStringLiteral("Push Button"),
        QStringLiteral("操作入口"),
        QStringLiteral("BasicComponents"),
        QStringLiteral("PushButton"),
        120.0,
        40.0,
        QVariantMap{{QStringLiteral("text"), QStringLiteral("Button")}},
        QVariantMap{{QStringLiteral("text"), QStringLiteral("string")}}
    ));

    registerWidget(makeWidgetMeta(
        QStringLiteral("IndustrialButton"),
        QStringLiteral("Industrial Button"),
        QStringLiteral("操作入口"),
        QStringLiteral("IndustrialComponents"),
        QStringLiteral("IndustrialButton"),
        120.0,
        60.0,
        QVariantMap{{QStringLiteral("label"), QStringLiteral("Industrial Button")}},
        QVariantMap{{QStringLiteral("label"), QStringLiteral("string")}}
    ));

    // 工业设备
    registerWidget(makeWidgetMeta(
        QStringLiteral("Valve"),
        QStringLiteral("Valve"),
        QStringLiteral("工业设备"),
        QStringLiteral("IndustrialComponents"),
        QStringLiteral("Valve"),
        100.0,
        100.0,
        QVariantMap{
            {QStringLiteral("open"), false}
        },
        QVariantMap{
            {QStringLiteral("open"), QStringLiteral("bool")},
            {QStringLiteral("tagName"), QStringLiteral("string")}
        }
    ));

    registerWidget(makeWidgetMeta(
        QStringLiteral("Tank"),
        QStringLiteral("Tank"),
        QStringLiteral("工业设备"),
        QStringLiteral("IndustrialComponents"),
        QStringLiteral("Tank"),
        120.0,
        180.0,
        QVariantMap{
            {QStringLiteral("level"), 0.5},
            {QStringLiteral("unit"), QStringLiteral("%")}
        },
        QVariantMap{
            {QStringLiteral("level"), QStringLiteral("number")},
            {QStringLiteral("unit"), QStringLiteral("string")},
            {QStringLiteral("tagName"), QStringLiteral("string")}
        }
    ));

    registerWidget(makeWidgetMeta(
        QStringLiteral("Motor"),
        QStringLiteral("Motor"),
        QStringLiteral("工业设备"),
        QStringLiteral("IndustrialComponents"),
        QStringLiteral("Motor"),
        120.0,
        120.0,
        QVariantMap{
            {QStringLiteral("running"), false}
        },
        QVariantMap{
            {QStringLiteral("running"), QStringLiteral("bool")},
            {QStringLiteral("tagName"), QStringLiteral("string")}
        }
    ));

    registerWidget(makeWidgetMeta(
        QStringLiteral("Pump"),
        QStringLiteral("Pump"),
        QStringLiteral("工业设备"),
        QStringLiteral("IndustrialComponents"),
        QStringLiteral("Pump"),
        120.0,
        120.0,
        QVariantMap{
            {QStringLiteral("running"), false}
        },
        QVariantMap{
            {QStringLiteral("running"), QStringLiteral("bool")},
            {QStringLiteral("tagName"), QStringLiteral("string")}
        }
    ));
}
