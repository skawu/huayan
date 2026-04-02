#include "widgetmetaregistry.h"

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

const WidgetMetaRegistry &WidgetMetaRegistry::instance()
{
    static WidgetMetaRegistry registry;
    return registry;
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
    registerWidget(makeWidgetMeta(
        QStringLiteral("TextLabel"),
        QStringLiteral("Text Label"),
        QStringLiteral("Basic"),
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
        QStringLiteral("PushButton"),
        QStringLiteral("Push Button"),
        QStringLiteral("Basic"),
        QStringLiteral("BasicComponents"),
        QStringLiteral("PushButton"),
        120.0,
        40.0,
        QVariantMap{{QStringLiteral("text"), QStringLiteral("Button")}},
        QVariantMap{{QStringLiteral("text"), QStringLiteral("string")}}
    ));

    registerWidget(makeWidgetMeta(
        QStringLiteral("Indicator"),
        QStringLiteral("Indicator"),
        QStringLiteral("Basic"),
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
        QStringLiteral("Valve"),
        QStringLiteral("Valve"),
        QStringLiteral("Industrial"),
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
        QStringLiteral("Industrial"),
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
        QStringLiteral("Industrial"),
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
        QStringLiteral("Industrial"),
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

    registerWidget(makeWidgetMeta(
        QStringLiteral("Gauge"),
        QStringLiteral("Gauge"),
        QStringLiteral("Industrial"),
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
        QStringLiteral("IndustrialButton"),
        QStringLiteral("Industrial Button"),
        QStringLiteral("Industrial"),
        QStringLiteral("IndustrialComponents"),
        QStringLiteral("IndustrialButton"),
        120.0,
        60.0,
        QVariantMap{{QStringLiteral("label"), QStringLiteral("Industrial Button")}},
        QVariantMap{{QStringLiteral("label"), QStringLiteral("string")}}
    ));

    registerWidget(makeWidgetMeta(
        QStringLiteral("IndustrialIndicator"),
        QStringLiteral("Industrial Indicator"),
        QStringLiteral("Industrial"),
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

    registerWidget(makeWidgetMeta(
        QStringLiteral("TrendChart"),
        QStringLiteral("Trend Chart"),
        QStringLiteral("Chart"),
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
        QStringLiteral("Chart"),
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
}
