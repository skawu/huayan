.pragma library

function cloneMap(source) {
    var result = ({})
    if (!source)
        return result
    for (var key in source)
        result[key] = source[key]
    return result
}

function metricCardItem(id, title, unit, x, y, tagName, fallback) {
    return {
        id: id,
        type: "IndustrialMetricCard",
        x: x,
        y: y,
        width: 240,
        height: 120,
        zIndex: 1,
        visible: true,
        properties: {
            title: title,
            unit: unit,
            value: fallback,
            status: "normal",
            assetId: "component.industrial.metric-card",
            fromAssetCatalog: true,
            runtimeEntryUri: "qrc:/huayan/runtime/components/HyIndustrialMetricCardRuntime.qml",
            designerEntryUri: "qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml"
        },
        bindingModels: [
            {
                id: "bind." + id + ".value",
                targetProperty: "value",
                sourceRef: tagName,
                sourcePath: "value",
                valueType: "double",
                fallback: fallback,
                fromStructuredModel: true
            }
        ]
    }
}

function pumpItem(id, title, x, y) {
    return {
        id: id,
        type: "IndustrialPump",
        x: x,
        y: y,
        width: 220,
        height: 150,
        zIndex: 2,
        visible: true,
        properties: {
            title: title,
            unitName: "P-01",
            running: true,
            fault: false,
            pressure: 1.28,
            flow: 86.5,
            assetId: "component.industrial.pump",
            fromAssetCatalog: true,
            runtimeEntryUri: "qrc:/huayan/runtime/components/HyIndustrialPumpRuntime.qml",
            designerEntryUri: "qrc:/huayan/designer/components/HyIndustrialPumpPreview.qml"
        },
        bindingModels: [
            {
                id: "bind." + id + ".running",
                targetProperty: "running",
                sourceRef: "pump.running",
                sourcePath: "value",
                valueType: "bool",
                fallback: true,
                fromStructuredModel: true
            },
            {
                id: "bind." + id + ".fault",
                targetProperty: "fault",
                sourceRef: "pump.fault",
                sourcePath: "value",
                valueType: "bool",
                fallback: false,
                fromStructuredModel: true
            }
        ],
        actionModels: [
            {
                id: "action." + id + ".start",
                trigger: "start",
                type: "writeTag",
                target: "pump.start",
                value: true,
                permission: "operator",
                enabled: true
            },
            {
                id: "action." + id + ".stop",
                trigger: "stop",
                type: "writeTag",
                target: "pump.stop",
                value: true,
                permission: "operator",
                enabled: true
            }
        ]
    }
}

function pumpStationOverviewStarterItems() {
    return [
        metricCardItem("asset-metric-pressure", "出口压力", "MPa", 96, 90, "pump.pressure", 1.28),
        metricCardItem("asset-metric-flow", "实时流量", "m³/h", 360, 90, "pump.flow", 86.5),
        pumpItem("asset-pump-01", "1# 排水泵", 690, 280)
    ]
}

function starterItemsForTemplate(templateKey, templateAssetId) {
    var key = templateKey || ""
    var assetId = templateAssetId || ""

    if (assetId === "template.pump-station.overview" || key === "template.pump-station.overview")
        return pumpStationOverviewStarterItems()

    return []
}

function applyStarterItems(page, templateKey, templateAssetId) {
    if (!page)
        return page

    var starterItems = starterItemsForTemplate(templateKey, templateAssetId)
    if (!starterItems || starterItems.length === 0)
        return page

    var patchedPage = cloneMap(page)
    patchedPage.items = starterItems
    patchedPage.assetTemplateId = templateAssetId || templateKey || ""
    return patchedPage
}
