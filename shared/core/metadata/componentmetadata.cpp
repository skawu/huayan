#include "componentmetadata.h"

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
    json["defaultProperties"] = QJsonObject::fromVariantMap(defaultProperties);
    json["editableProperties"] = QJsonObject::fromVariantMap(editableProperties);
    json["bindableProperties"] = QJsonObject::fromVariantMap(bindableProperties);
    json["actions"] = QJsonObject::fromVariantMap(actions);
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
    metadata.defaultProperties = json.value("defaultProperties").toObject().toVariantMap();
    metadata.editableProperties = json.value("editableProperties").toObject().toVariantMap();
    metadata.bindableProperties = json.value("bindableProperties").toObject().toVariantMap();
    metadata.actions = json.value("actions").toObject().toVariantMap();
    return metadata;
}

ComponentMetadata ComponentMetadata::fromVariantMap(const QVariantMap &map)
{
    return fromJson(QJsonObject::fromVariantMap(map));
}

const ComponentMetadataRegistry &ComponentMetadataRegistry::builtins()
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
        QStringLiteral("IndustrialConveyorSegment"),
        QStringLiteral("工业输送段"),
        QStringLiteral("Main Conveyor"),
        QStringLiteral("P0 Process"),
        QStringLiteral("runtime/components/IndustrialConveyorSegment.qml"),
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
        QStringLiteral("IndustrialEquipmentBlock"),
        QStringLiteral("工业设备块"),
        QStringLiteral("Crusher Unit"),
        QStringLiteral("P0 Process"),
        QStringLiteral("runtime/components/IndustrialEquipmentBlock.qml"),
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
        QStringLiteral("IndustrialSiloUnit"),
        QStringLiteral("工业筒仓单元"),
        QStringLiteral("Storage Bin"),
        QStringLiteral("P0 Process"),
        QStringLiteral("runtime/components/IndustrialSiloUnit.qml"),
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
        QStringLiteral("IndustrialVideoTile"),
        QStringLiteral("工业视频卡片"),
        QStringLiteral("Video Wall"),
        QStringLiteral("P0 Video"),
        QStringLiteral("runtime/components/IndustrialVideoTile.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Feed 01")},
            {QStringLiteral("status"), QStringLiteral("Online")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("status"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("status"), QStringLiteral("tag")},
            {QStringLiteral("latency"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openCamera"), QStringLiteral("page")},
            {QStringLiteral("toggleFullscreen"), QStringLiteral("command")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialMetricCard"),
        QStringLiteral("工业指标卡"),
        QStringLiteral("KPI / Summary"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/components/IndustrialMetricCard.qml"),
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("Throughput")},
            {QStringLiteral("valueText"), QStringLiteral("820 t/h")}
        },
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("string")},
            {QStringLiteral("valueText"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("valueText"), QStringLiteral("tag")},
            {QStringLiteral("trend"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openTrend"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialAlarmTable"),
        QStringLiteral("工业告警表"),
        QStringLiteral("Alarm / Event"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/components/IndustrialAlarmTable.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Alarm Verification")},
            {QStringLiteral("rowCount"), 6}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("rowCount"), QStringLiteral("int")}
        },
        QVariantMap{
            {QStringLiteral("activeAlarms"), QStringLiteral("tag")},
            {QStringLiteral("latestEvent"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("ackSelected"), QStringLiteral("command")},
            {QStringLiteral("openAlarmPanel"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialFlowConnector"),
        QStringLiteral("工业流程连接段"),
        QStringLiteral("Transfer Chute"),
        QStringLiteral("P0 Process"),
        QStringLiteral("runtime/components/IndustrialFlowConnector.qml"),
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
        QStringLiteral("Monitoring Blocks"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/components/IndustrialStatusCard.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Area Health")},
            {QStringLiteral("statusText"), QStringLiteral("Healthy")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")},
            {QStringLiteral("statusText"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("statusText"), QStringLiteral("tag")},
            {QStringLiteral("healthScore"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openDetail"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialSummaryStrip"),
        QStringLiteral("工业摘要信息带"),
        QStringLiteral("Summary Strip"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/components/IndustrialSummaryStrip.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Operations Summary")},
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
            {QStringLiteral("openSummary"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialOverviewSummaryRail"),
        QStringLiteral("总览状态侧栏"),
        QStringLiteral("Status / Alarm Rails"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/components/IndustrialOverviewSummaryRail.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("State / Alarm Rail")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("alarmCount"), QStringLiteral("tag")},
            {QStringLiteral("eventState"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openAlarmPanel"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialOverviewBottomSummary"),
        QStringLiteral("总览底部信息带"),
        QStringLiteral("Summary Strip"),
        QStringLiteral("P0 Overview"),
        QStringLiteral("runtime/components/IndustrialOverviewBottomSummary.qml"),
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("Operations Summary")}
        },
        QVariantMap{
            {QStringLiteral("title"), QStringLiteral("string")}
        },
        QVariantMap{
            {QStringLiteral("dispatchState"), QStringLiteral("tag")},
            {QStringLiteral("alarmFocus"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("openDispatch"), QStringLiteral("page")}
        }
    ));

    registerMetadata(makeComponentMetadata(
        QStringLiteral("IndustrialStatusLight"),
        QStringLiteral("工业状态灯"),
        QStringLiteral("Route Marker"),
        QStringLiteral("P0 Process"),
        QStringLiteral("runtime/components/IndustrialStatusLight.qml"),
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("A")},
            {QStringLiteral("active"), false}
        },
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("string")},
            {QStringLiteral("active"), QStringLiteral("bool")}
        },
        QVariantMap{
            {QStringLiteral("active"), QStringLiteral("tag")}
        },
        QVariantMap{
            {QStringLiteral("toggleState"), QStringLiteral("command")}
        }
    ));
}
