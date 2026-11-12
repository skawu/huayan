.pragma library

import "DesignerCatalogs.js" as Catalogs

// 设计器元数据 / 资产 / 控件种类解析的纯函数集合，从 HyDesignerWindow.qml 主壳抽离，
// 降低主壳体量。配合 T6-1（拆分 HyDesignerWindow.qml）。
// 仅依赖入参与 Catalogs 常量，不引用任何窗口级状态，可安全作为 .pragma library 复用。

function slugify(text) {
    return text.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-+|-+$/g, "")
}

function assetRelativePath(fileName) {
    var devices = ["dev_camera.svg", "dev_silo.svg", "dev_motor.svg", "dev_crusher.svg",
        "dev_fan.svg", "dev_valve.svg", "dev_pump.svg", "dev_conveyor.svg", "dev_sensor.svg", "dev_gauge.svg"]
    var processIcons = ["proc_flow_arrow.svg", "proc_divider.svg", "proc_connector.svg"]
    var icons = ["ic_alarm.svg", "ic_alarm_ack.svg", "ic_device_online.svg", "ic_device_offline.svg",
        "ic_status_normal.svg", "ic_status_abnormal.svg", "ic_play.svg", "ic_pause.svg",
        "ic_video.svg", "ic_trend.svg", "ic_history.svg", "ic_settings.svg",
        "ic_user.svg", "ic_project.svg", "ic_save.svg", "ic_open.svg",
        "ic_refresh.svg", "ic_search.svg", "ic_zoom_in.svg", "ic_zoom_out.svg"]
    var placeholders = ["ph_video.svg", "ph_trend_bg.svg", "ph_no_data.svg", "ph_empty_alarm.svg", "ph_empty_page.svg"]
    var backgrounds = ["bg_dark_panel.svg", "bg_card_texture.svg", "bg_monitor_deco.svg"]
    if (devices.indexOf(fileName) >= 0)
        return "qrc:/assets/primitives/devices/" + fileName
    if (processIcons.indexOf(fileName) >= 0)
        return "qrc:/assets/primitives/process/" + fileName
    if (icons.indexOf(fileName) >= 0)
        return "qrc:/assets/primitives/icons/" + fileName
    if (placeholders.indexOf(fileName) >= 0)
        return "qrc:/assets/primitives/placeholders/" + fileName
    if (backgrounds.indexOf(fileName) >= 0)
        return "qrc:/assets/primitives/backgrounds/" + fileName
    return "qrc:/assets/primitives/devices/" + fileName
}

function kindDefaultIconFile(kind) {
    switch (kind) {
    case "Conveyor":
    case "HyIndustrialConveyorSegment":
        return "dev_conveyor.svg"
    case "Silo":
    case "HyIndustrialSiloUnit":
    case "Tank":
        return "dev_silo.svg"
    case "EquipmentBlock":
    case "HyIndustrialEquipmentBlock":
        return "dev_crusher.svg"
    case "Feeder":
        return "dev_conveyor.svg"
    case "FlowConnector":
    case "HyIndustrialFlowConnector":
        return "proc_flow_arrow.svg"
    case "StatusLight":
    case "IndustrialStatusLight":
    case "Indicator":
    case "IndustrialIndicator":
    case "StatusCard":
    case "IndustrialStatusCard":
        return "ic_status_normal.svg"
    case "Pump":
        return "dev_pump.svg"
    case "Valve":
        return "dev_valve.svg"
    case "Motor":
        return "dev_motor.svg"
    case "Gauge":
    case "MetricCard":
    case "IndustrialMetricCard":
        return "dev_gauge.svg"
    case "TrendPanel":
    case "HyIndustrialTrendPanel":
    case "TrendChart":
        return "proc_flow_arrow.svg"
    case "EventTable":
    case "IndustrialAlarmTable":
    case "HyIndustrialEventList":
        return "ic_alarm.svg"
    case "IndustrialActionEntry":
        return "proc_flow_arrow.svg"
    case "IndustrialLabeledValue":
        return "dev_gauge.svg"
    case "VideoTile":
    case "HyIndustrialVideoTile":
        return "ph_video.svg"
    case "PageHeader":
    case "IndustrialPageHeader":
    case "SummaryStrip":
    case "IndustrialSummaryStrip":
    case "SideStatusPanel":
    case "HyIndustrialSideStatusPanel":
    case "RegionPanel":
    case "HyIndustrialRegionPanel":
        return "proc_divider.svg"
    default:
        return ""
    }
}

function kindDefaultSize(kind) {
    switch (kind) {
    case "PageHeader":
    case "IndustrialPageHeader":
        return { width: 520, height: 96 }
    case "SummaryStrip":
    case "IndustrialSummaryStrip":
        return { width: 420, height: 86 }
    case "RegionPanel":
    case "HyIndustrialRegionPanel":
        return { width: 340, height: 180 }
    case "MetricCard":
    case "IndustrialMetricCard":
    case "StatusCard":
    case "IndustrialStatusCard":
        return { width: 220, height: 116 }
    case "EventTable":
    case "IndustrialAlarmTable":
    case "HyIndustrialEventList":
        return { width: 420, height: 160 }
    case "TrendPanel":
    case "HyIndustrialTrendPanel":
        return { width: 300, height: 170 }
    case "IndustrialActionEntry":
        return { width: 220, height: 100 }
    case "IndustrialLabeledValue":
        return { width: 280, height: 66 }
    case "SideStatusPanel":
    case "HyIndustrialSideStatusPanel":
        return { width: 280, height: 240 }
    case "VideoTile":
    case "HyIndustrialVideoTile":
        return { width: 280, height: 180 }
    case "Conveyor":
    case "HyIndustrialConveyorSegment":
        return { width: 220, height: 72 }
    case "Silo":
    case "HyIndustrialSiloUnit":
        return { width: 160, height: 210 }
    case "EquipmentBlock":
    case "HyIndustrialEquipmentBlock":
        return { width: 180, height: 116 }
    case "FlowConnector":
    case "HyIndustrialFlowConnector":
        return { width: 170, height: 56 }
    case "StatusLight":
    case "IndustrialStatusLight":
        return { width: 80, height: 80 }
    case "AssetIcon":
        return { width: 132, height: 108 }
    default:
        return { width: 140, height: 92 }
    }
}

function templateMeta(templateKey) {
    var catalog = Catalogs.templateCatalog()
    for (var i = 0; i < catalog.length; ++i) {
        if (catalog[i].key === templateKey) {
            return catalog[i]
        }
    }
    return catalog[0]
}

function templateLabel(templateKey) {
    return templateMeta(templateKey).label
}

function assetAccent(assetCategory) {
    if (assetCategory.indexOf("Video") >= 0 || assetCategory.indexOf("Camera") >= 0) return "#59a8ff"
    if (assetCategory.indexOf("Warning") >= 0 || assetCategory.indexOf("Alarm") >= 0) return "#ffb54a"
    if (assetCategory.indexOf("Motor") >= 0 || assetCategory.indexOf("Pump") >= 0) return "#44d6b3"
    return "#4bb7ff"
}

function isOverviewP0LibraryCategory(categoryName) {
    return categoryName === "P0 Overview Presets"
            || categoryName === "Overview Header"
            || categoryName === "KPI / Summary"
            || categoryName === "Monitoring Blocks"
            || categoryName === "Status / Alarm Rails"
            || categoryName === "Summary Strip"
}

function isVideoP0LibraryCategory(categoryName) {
    return categoryName === "P0 Video Presets"
            || categoryName === "Video Header"
            || categoryName === "Video Wall"
            || categoryName === "Monitor Summary"
            || categoryName === "Alarm / Event"
            || categoryName === "Joint Monitor Strip"
}

function isProcessP0LibraryCategory(categoryName) {
    return categoryName === "P0 Presets"
            || categoryName === "Main Conveyor"
            || categoryName === "Drive End / Tail End"
            || categoryName === "Crusher Unit"
            || categoryName === "Feeder Unit"
            || categoryName === "Transfer Chute"
            || categoryName === "Storage Bin"
            || categoryName === "Route Marker"
            || categoryName === "Local Annotation"
}

function isOverviewP0AssetCategory(categoryName) {
    return categoryName === "Overview Signals"
            || categoryName === "Overview Alerts"
}

function isProcessP0AssetCategory(categoryName) {
    return categoryName === "Conveying Mainline"
            || categoryName === "Transfer / Chute"
            || categoryName === "Storage"
            || categoryName === "Crushing / Feeding"
            || categoryName === "Route Status"
}

function isVideoP0AssetCategory(categoryName) {
    return categoryName === "Video & Monitoring"
            || categoryName === "Video Operations"
}

function isMetadataDrivenKind(kind) {
    return kind === "HyIndustrialConveyorSegment"
            || kind === "HyIndustrialEquipmentBlock"
            || kind === "HyIndustrialSiloUnit"
            || kind === "HyIndustrialVideoTile"
            || kind === "IndustrialMetricCard"
            || kind === "IndustrialAlarmTable"
            || kind === "IndustrialActionEntry"
            || kind === "IndustrialLabeledValue"
}

function normalizeMetadataCategory(categoryName) {
    if (categoryName === "KPI / Summary" || categoryName === "Summary Strip" || categoryName === "Data Pair" || categoryName === "数据展示") return "数据展示"
    if (categoryName === "Monitoring Blocks" || categoryName === "状态反馈") return "状态反馈"
    if (categoryName === "Action / Command" || categoryName === "操作入口") return "操作入口"
    if (categoryName === "Alarm / Event" || categoryName === "告警/列表") return "告警/列表"
    if (categoryName === "Video Wall" || categoryName === "视频/监控") return "视频/监控"
    if (categoryName === "Main Conveyor" || categoryName === "Crusher Unit" || categoryName === "Storage Bin" || categoryName === "Transfer Chute" || categoryName === "Route Marker" || categoryName === "工业设备") return "工业设备"
    return categoryName
}

function metadataFill(categoryName) {
    categoryName = normalizeMetadataCategory(categoryName)
    if (categoryName === "Main Conveyor") return "#4ed4bf"
    if (categoryName === "Crusher Unit") return "#ff9966"
    if (categoryName === "Storage Bin") return "#5dc6ff"
    if (categoryName === "Video Wall") return "#5d9fff"
    if (categoryName === "KPI / Summary") return "#2ec5ff"
    if (categoryName === "Alarm / Event") return "#ffb347"
    if (categoryName === "数据展示") return "#2ec5ff"
    if (categoryName === "状态反馈") return "#2fd6a7"
    if (categoryName === "操作入口") return "#24c996"
    if (categoryName === "告警/列表") return "#ffb347"
    if (categoryName === "视频/监控") return "#5d9fff"
    if (categoryName === "工业设备") return "#4ed4bf"
    return "#4eb2ff"
}

function metadataDetail(entry) {
    return entry.designerGroup + " | " + entry.runtimeEntry
}

function metadataFieldGroupLabel(groupKey) {
    if (groupKey === "text") return "文本"
    if (groupKey === "layout") return "布局"
    if (groupKey === "status") return "状态"
    if (groupKey === "action") return "动作"
    return "基础"
}

function metadataFieldLabel(fieldName) {
    var labels = ({
        "title": "标题",
        "label": "标签",
        "value": "值",
        "unit": "单位",
        "hint": "提示",
        "statusText": "状态文本",
        "status": "状态",
        "severity": "严重级别",
        "subtitle": "副标题",
        "sectionTag": "分区标签",
        "actionId": "动作ID",
        "actionName": "动作名称",
        "cardWidth": "卡片宽度",
        "cardHeight": "卡片高度",
        "cardSpacing": "卡片间距",
        "items": "条目列表",
        "rows": "行数据",
        "trend": "趋势",
        "emphasis": "强调",
        "summaryValue": "摘要值",
        "summaryLabel": "摘要标签"
    })
    return labels[fieldName] ? labels[fieldName] : fieldName
}

function metadataDisplayLabel(fieldName) {
    return metadataFieldLabel(fieldName)
}

function parseWholeNumber(text, fallbackValue) {
    var parsed = parseInt(text, 10)
    return isNaN(parsed) ? fallbackValue : parsed
}

function metadataFieldGroupKey(fieldName, fieldType) {
    if (fieldName === "title" || fieldName === "label" || fieldName === "subtitle" || fieldName === "sectionTag" || fieldName === "statusText" || fieldName === "hint") {
        return "text"
    }
    if (fieldName === "cardWidth" || fieldName === "cardHeight" || fieldName === "cardSpacing" || fieldName === "unit") {
        return "layout"
    }
    if (fieldName === "status" || fieldName === "severity" || fieldName === "state" || fieldName === "disabled" || fieldName === "emphasis" || fieldType === "bool") {
        return "status"
    }
    if (fieldName === "actionId" || fieldName === "actionName") {
        return "action"
    }
    return "basic"
}

function metadataEditableFields(metadata) {
    var editable = metadata && metadata.editableProperties ? metadata.editableProperties : ({})
    var defaults = metadata && metadata.defaultProperties ? metadata.defaultProperties : ({})
    var supported = ["string", "bool", "int", "number", "double", "array"]
    var preferredOrder = ["title", "label", "value", "unit", "statusText", "status", "severity", "subtitle", "sectionTag", "actionId", "actionName", "cardWidth", "cardHeight", "cardSpacing"]
    var result = []
    var keys = []

    for (var editableKey in editable) {
        if (supported.indexOf(String(editable[editableKey])) >= 0 || String(editable[editableKey]).indexOf("choice:") === 0) {
            keys.push(editableKey)
        }
    }

    for (var i = 0; i < preferredOrder.length; ++i) {
        var key = preferredOrder[i]
        if (keys.indexOf(key) >= 0) {
            result.push({
                name: key,
                fieldType: String(editable[key]),
                defaultValue: defaults[key],
                group: metadataFieldGroupKey(key, String(editable[key])),
                groupTitle: metadataFieldGroupLabel(metadataFieldGroupKey(key, String(editable[key])))
            })
        }
    }

    for (var keyIndex = 0; keyIndex < keys.length; ++keyIndex) {
        var fieldName = keys[keyIndex]
        var alreadyIncluded = false
        for (var resultIndex = 0; resultIndex < result.length; ++resultIndex) {
            if (result[resultIndex].name === fieldName) {
                alreadyIncluded = true
                break
            }
        }
        if (!alreadyIncluded) {
            result.push({
                name: fieldName,
                fieldType: String(editable[fieldName]),
                defaultValue: defaults[fieldName],
                group: metadataFieldGroupKey(fieldName, String(editable[fieldName])),
                groupTitle: metadataFieldGroupLabel(metadataFieldGroupKey(fieldName, String(editable[fieldName])))
            })
        }
    }

    return result.slice(0, 8)
}

function metadataEditableFieldGroups(metadata) {
    var fields = metadataEditableFields(metadata)
    var groupOrder = ["basic", "text", "layout", "status", "action"]
    var grouped = []
    var groupMap = ({})

    for (var i = 0; i < fields.length; ++i) {
        var field = fields[i]
        var groupKey = metadataFieldGroupKey(field.name, field.fieldType)
        if (!groupMap[groupKey]) {
            groupMap[groupKey] = {
                key: groupKey,
                title: metadataFieldGroupLabel(groupKey),
                fields: []
            }
            grouped.push(groupMap[groupKey])
        }
        groupMap[groupKey].fields.push(field)
    }

    grouped.sort(function(left, right) {
        return groupOrder.indexOf(left.key) - groupOrder.indexOf(right.key)
    })
    return grouped
}

function metadataFieldChoices(fieldType) {
    if (!fieldType || String(fieldType).indexOf("choice:") !== 0) {
        return []
    }
    return String(fieldType).slice(7).split("|")
}

function metadataBindablePropertyNames(metadata) {
    var bindables = metadata && metadata.bindableProperties ? metadata.bindableProperties : ({})
    var result = []
    for (var propertyName in bindables) {
        result.push(propertyName)
    }
    result.sort()
    return result
}

function metadataBindableValueType(metadata, propertyName) {
    if (!metadata || !metadata.bindableProperties || !propertyName || !metadata.bindableProperties[propertyName]) {
        return ""
    }
    var valueType = String(metadata.bindableProperties[propertyName])
    return valueType === "tag" ? "" : valueType
}

function metadataActionTriggerNames(metadata) {
    var triggers = []
    var actionMap = metadata && metadata.actions ? metadata.actions : ({})
    for (var actionName in actionMap) {
        if (triggers.indexOf(actionName) < 0) {
            triggers.push(actionName)
        }
    }

    var propertyNames = []
    var editable = metadata && metadata.editableProperties ? metadata.editableProperties : ({})
    var bindables = metadata && metadata.bindableProperties ? metadata.bindableProperties : ({})
    for (var editableName in editable) {
        if (propertyNames.indexOf(editableName) < 0) {
            propertyNames.push(editableName)
        }
    }
    for (var bindableName in bindables) {
        if (propertyNames.indexOf(bindableName) < 0) {
            propertyNames.push(bindableName)
        }
    }

    propertyNames.sort()
    for (var i = 0; i < propertyNames.length; ++i) {
        var signalName = propertyNames[i] + "Changed"
        if (triggers.indexOf(signalName) < 0) {
            triggers.push(signalName)
        }
    }

    triggers.sort()
    return triggers
}

function deriveBindingModels(bindingMap, existingModels, widgetId) {
    var models = []
    var nextBindings = bindingMap || ({})
    var hasWeakBindings = false
    for (var bindingName in nextBindings) {
        hasWeakBindings = true
        var bindingValue = nextBindings[bindingName]
        var bindingModel = {
            id: (widgetId || "widget") + "-binding-" + bindingName,
            sourceType: "tag",
            sourceRef: "",
            sourcePath: "value",
            targetProperty: bindingName,
            transformExpression: "",
            enabled: true,
            options: {}
        }

        if (typeof bindingValue === "string") {
            bindingModel.sourceRef = bindingValue
        } else if (bindingValue && typeof bindingValue === "object") {
            bindingModel.sourceRef = bindingValue.tag || ""
            bindingModel.sourcePath = bindingValue.sourcePath || "value"
            if (bindingValue.transformExpression !== undefined) {
                bindingModel.transformExpression = bindingValue.transformExpression
            }
            if (bindingValue.enabled !== undefined) {
                bindingModel.enabled = bindingValue.enabled !== false
            }
            var nextOptions = {}
            if (bindingValue.fallbackValue !== undefined) {
                nextOptions.fallbackValue = bindingValue.fallbackValue
                nextOptions.fallback = bindingValue.fallbackValue
            } else if (bindingValue.fallback !== undefined) {
                nextOptions.fallbackValue = bindingValue.fallback
                nextOptions.fallback = bindingValue.fallback
            }
            if (bindingValue.valueType !== undefined) {
                nextOptions.valueType = bindingValue.valueType
            }
            bindingModel.options = nextOptions
        }

        models.push(bindingModel)
    }

    if (hasWeakBindings) {
        return models
    }

    return existingModels || []
}

function deriveActionModels(actionMap, existingModels, widgetId) {
    var models = []
    var nextActions = actionMap || ({})
    var hasWeakActions = false

    for (var signalName in nextActions) {
        hasWeakActions = true
        var signalActions = nextActions[signalName]
        var actionList = []
        if (Array.isArray(signalActions)) {
            actionList = signalActions
        } else if (signalActions && typeof signalActions === "object") {
            actionList = [signalActions]
        }

        for (var actionIndex = 0; actionIndex < actionList.length; ++actionIndex) {
            var actionValue = actionList[actionIndex]
            if (!actionValue || typeof actionValue !== "object") {
                continue
            }

            var parameters = Object.assign({}, actionValue)
            delete parameters.type
            models.push({
                id: (widgetId || "widget") + "-action-" + signalName + "-" + actionIndex,
                type: actionValue.type || "",
                title: signalName,
                trigger: signalName,
                enabled: actionValue.enabled !== false,
                parameters: parameters
            })
        }
    }

    if (hasWeakActions) {
        return models
    }

    return existingModels || []
}

function rebuildBindingsFromModels(bindingModels, fallbackBindings) {
    if (!bindingModels || bindingModels.length === 0) {
        return fallbackBindings || ({})
    }

    var bindingMap = {}
    for (var i = 0; i < bindingModels.length; ++i) {
        var bindingModel = bindingModels[i]
        if (!bindingModel || !bindingModel.targetProperty || bindingModel.enabled === false) {
            continue
        }

        bindingMap[bindingModel.targetProperty] = {
            tag: bindingModel.sourceRef || "",
            sourcePath: bindingModel.sourcePath || "value",
            fallbackValue: bindingModel.options
                           ? (bindingModel.options.fallbackValue !== undefined
                              ? bindingModel.options.fallbackValue
                              : bindingModel.options.fallback)
                           : undefined,
            fallback: bindingModel.options
                      ? (bindingModel.options.fallback !== undefined
                         ? bindingModel.options.fallback
                         : bindingModel.options.fallbackValue)
                      : undefined,
            valueType: bindingModel.options ? bindingModel.options.valueType : undefined,
            transformExpression: bindingModel.transformExpression || "",
            enabled: bindingModel.enabled !== false
        }
    }
    return bindingMap
}

function displayPropertyName(widgetData) {
    if (!widgetData || !widgetData.properties) {
        return ""
    }

    var props = widgetData.properties
    if (props.labelText !== undefined) return "labelText"
    if (props.text !== undefined) return "text"
    if (props.label !== undefined) return "label"
    if (props.title !== undefined) return "title"
    return ""
}

function widgetDisplayLabel(widgetData, fallbackLabel) {
    var propertyName = displayPropertyName(widgetData)
    if (propertyName.length > 0 && widgetData.properties[propertyName] !== undefined) {
        return String(widgetData.properties[propertyName])
    }
    return fallbackLabel || widgetData.type || "Component"
}

function setWidgetDisplayLabel(widgetData, label) {
    var propertyName = displayPropertyName(widgetData)
    if (propertyName.length > 0) {
        var nextProperties = Object.assign({}, widgetData.properties || {})
        nextProperties[propertyName] = label
        widgetData.properties = nextProperties
    }
}

function cloneData(value) {
    return JSON.parse(JSON.stringify(value))
}

// templateStarterItems 通过 createNode 工厂回调创建节点数据，
// 由主壳传入 createDesignerNodeData（其依赖窗口级 nextComponentIndex），保持模块无状态。
function templateStarterItems(templateKey, createNode) {
    var fill = {
        "overview-p0": "#35b8ff",
        overview: "#35b8ff",
        "process-p0": "#1fd2c4",
        process: "#33d1b1",
        detail: "#ffb462",
        "video-p0": "#5d9fff",
        video: "#5d9fff"
    }[templateKey] || "#4eb2ff"

    if (templateKey === "overview-p0") {
        return [
            createNode("HyIndustrialOverviewHeaderSection", "P0 Overview Header", fill, 48, 32, 1180, 96, { templateRole: "header", templateVariant: "overview-p0" }),
            createNode("HyIndustrialOverviewKpiBand", "Overview KPI Band", "#2ec5ff", 64, 150, 1040, 136, { templateRole: "metric", templateVariant: "overview-p0" }),
            createNode("HyIndustrialOverviewMainRegion", "P0 Overview Main Region", "#2f93ff", 64, 306, 1398, 560, { templateRole: "layout", templateVariant: "overview-p0" }),
            createNode("HyIndustrialOverviewSummaryRail", "Overview Summary Rail", "#46d0c7", 1492, 306, 286, 560, { templateRole: "monitoring", templateVariant: "overview-p0" }),
            createNode("HyIndustrialOverviewBottomSummary", "Overview Bottom Summary", "#27c89f", 64, 888, 1714, 130, { templateRole: "summary", templateVariant: "overview-p0" })
        ]
    }

    if (templateKey === "process-p0") {
        return [
            createNode("IndustrialPageHeader", "P0 Process Header", fill, 56, 40, 760, 96, { templateRole: "header", templateVariant: "process-p0" }),
            createNode("HyIndustrialRegionPanel", "P0 Mainline Region", "#279cff", 72, 178, 1280, 530, { templateRole: "layout", templateVariant: "process-p0" }),
            createNode("HyIndustrialSiloUnit", "Raw Coal Bin", "#59bfff", 104, 286, 176, 212, { templateRole: "process", assetHint: "silo-realistic.svg", templateVariant: "process-p0" }),
            createNode("HyIndustrialConveyorSegment", "CV-01", "#3dd3b8", 292, 344, 230, 74, { templateRole: "process", assetHint: "belt-conveyor-realistic.svg", templateVariant: "process-p0" }),
            createNode("HyIndustrialEquipmentBlock", "Crusher", "#ff9d6b", 540, 312, 180, 124, { templateRole: "process", assetHint: "crusher-realistic.svg", templateVariant: "process-p0" }),
            createNode("HyIndustrialConveyorSegment", "CV-02", "#3dd3b8", 736, 344, 234, 74, { templateRole: "process", assetHint: "belt-conveyor-realistic.svg", templateVariant: "process-p0" }),
            createNode("HyIndustrialEquipmentBlock", "Feeder Gate", "#59c9ff", 984, 308, 160, 124, { templateRole: "process", assetHint: "feeder-realistic.svg", templateVariant: "process-p0" }),
            createNode("HyIndustrialSiloUnit", "Silo A", "#59bfff", 1180, 250, 176, 212, { templateRole: "process", assetHint: "silo-realistic.svg", templateVariant: "process-p0" }),
            createNode("HyIndustrialSiloUnit", "Silo B", "#59bfff", 1180, 478, 176, 212, { templateRole: "process", assetHint: "silo-realistic.svg", templateVariant: "process-p0" }),
            createNode("IndustrialStatusLight", "Route A", "#4fe4a3", 1054, 250, 82, 82, { templateRole: "process", templateVariant: "process-p0" }),
            createNode("IndustrialStatusLight", "Route B", "#f7b34a", 1054, 470, 82, 82, { templateRole: "process", templateVariant: "process-p0" }),
            createNode("HyIndustrialSideStatusPanel", "Dispatch And Route Health", "#46d0c7", 1466, 180, 316, 328, { templateRole: "monitoring", templateVariant: "process-p0" }),
            createNode("IndustrialSummaryStrip", "P0 Route Notes", "#27c89f", 96, 904, 760, 92, { templateRole: "summary", templateVariant: "process-p0" })
        ]
    }

    if (templateKey === "process") {
        return [
            createNode("IndustrialPageHeader", "Process Header", fill, 56, 48, 600, 96, { templateRole: "header" }),
            createNode("HyIndustrialConveyorSegment", "Conveyor A", "#3dd3b8", 92, 230, 260, 72, { templateRole: "process" }),
            createNode("HyIndustrialFlowConnector", "Flow Segment", "#4bb7ff", 360, 236, 180, 56, { templateRole: "process" }),
            createNode("HyIndustrialEquipmentBlock", "Crusher Unit", "#ff9d6b", 560, 214, 180, 116, { templateRole: "process" }),
            createNode("HyIndustrialSiloUnit", "Silo 01", "#59bfff", 812, 172, 176, 212, { templateRole: "process" }),
            createNode("IndustrialStatusLight", "Feed State", "#4fe4a3", 1028, 206, 82, 82, { templateRole: "process" }),
            createNode("HyIndustrialSideStatusPanel", "Process Side Status", "#46d0c7", 1468, 172, 316, 328, { templateRole: "monitoring" }),
            createNode("IndustrialSummaryStrip", "Operator Notes", "#27c89f", 104, 900, 540, 90, { templateRole: "summary" })
        ]
    }

    if (templateKey === "detail") {
        return [
            createNode("IndustrialPageHeader", "Detail Header", fill, 56, 48, 620, 96, { templateRole: "header" }),
            createNode("IndustrialMetricCard", "Output KPI", "#3dc7ff", 92, 206, 220, 116, { templateRole: "metric" }),
            createNode("IndustrialMetricCard", "Energy KPI", "#ffb462", 336, 206, 220, 116, { templateRole: "metric" }),
            createNode("HyIndustrialTrendPanel", "Subsystem Trend", "#58ccff", 92, 372, 480, 198, { templateRole: "trend" }),
            createNode("IndustrialAlarmTable", "Event Table", "#ffb347", 612, 372, 520, 198, { templateRole: "events" }),
            createNode("HyIndustrialSideStatusPanel", "System Summary", "#42d0c4", 1460, 172, 320, 320, { templateRole: "summary" }),
            createNode("IndustrialSummaryStrip", "Detail Notes", "#2cc8a0", 96, 912, 640, 90, { templateRole: "summary" })
        ]
    }

    if (templateKey === "video-p0") {
        return [
            createNode("IndustrialPageHeader", "P0 Video Header", fill, 56, 40, 960, 96, { templateRole: "header", templateVariant: "video-p0" }),
            createNode("HyIndustrialVideoTile", "Cam-01", "#5d9fff", 84, 178, 420, 228, { templateRole: "video", templateVariant: "video-p0" }),
            createNode("HyIndustrialVideoTile", "Cam-02", "#ffb347", 84, 426, 420, 236, { templateRole: "video", templateVariant: "video-p0" }),
            createNode("HyIndustrialVideoTile", "Cam-03", "#5d9fff", 526, 178, 312, 204, { templateRole: "video", templateVariant: "video-p0" }),
            createNode("HyIndustrialVideoTile", "Cam-04", "#5d9fff", 856, 178, 312, 204, { templateRole: "video", templateVariant: "video-p0" }),
            createNode("HyIndustrialVideoTile", "Cam-05", "#5d9fff", 526, 402, 312, 204, { templateRole: "video", templateVariant: "video-p0" }),
            createNode("HyIndustrialVideoTile", "Cam-06", "#5d9fff", 856, 402, 312, 204, { templateRole: "video", templateVariant: "video-p0" }),
            createNode("IndustrialAlarmTable", "Operations Rail", "#ffb347", 1260, 178, 452, 242, { templateRole: "events", templateVariant: "video-p0" }),
            createNode("HyIndustrialEventList", "Event Queue", "#ffb347", 1260, 438, 452, 164, { templateRole: "events", templateVariant: "video-p0" }),
            createNode("HyIndustrialSideStatusPanel", "Monitor Status", "#42d0c4", 1260, 620, 452, 180, { templateRole: "summary", templateVariant: "video-p0" }),
            createNode("IndustrialSummaryStrip", "Joint Monitor Band", "#2cc8a0", 84, 906, 1628, 96, { templateRole: "summary", templateVariant: "video-p0" })
        ]
    }

    if (templateKey === "video") {
        return [
            createNode("IndustrialPageHeader", "Video Header", fill, 56, 48, 620, 96, { templateRole: "header" }),
            createNode("HyIndustrialVideoTile", "Camera 01", "#5d9fff", 88, 198, 300, 190, { templateRole: "video" }),
            createNode("HyIndustrialVideoTile", "Camera 02", "#5d9fff", 412, 198, 300, 190, { templateRole: "video" }),
            createNode("HyIndustrialVideoTile", "Camera 03", "#5d9fff", 88, 410, 300, 190, { templateRole: "video" }),
            createNode("HyIndustrialVideoTile", "Camera 04", "#5d9fff", 412, 410, 300, 190, { templateRole: "video" }),
            createNode("IndustrialAlarmTable", "Alarm Table", "#ffb347", 760, 198, 540, 240, { templateRole: "events" }),
            createNode("HyIndustrialTrendPanel", "Trend Panel", "#58ccff", 760, 470, 300, 160, { templateRole: "trend" }),
            createNode("HyIndustrialSideStatusPanel", "Side Status", "#42d0c4", 1460, 172, 320, 328, { templateRole: "summary" }),
            createNode("IndustrialSummaryStrip", "Video Notes", "#2cc8a0", 96, 918, 720, 88, { templateRole: "summary" })
        ]
    }

    return [
        createNode("IndustrialPageHeader", "Overview Header", fill, 56, 48, 620, 96, { templateRole: "header" }),
        createNode("IndustrialMetricCard", "Throughput KPI", "#2ec5ff", 92, 200, 220, 116, { templateRole: "metric" }),
        createNode("IndustrialMetricCard", "Energy KPI", "#ffb462", 336, 200, 220, 116, { templateRole: "metric" }),
        createNode("IndustrialStatusCard", "Line Status", "#38d39f", 612, 200, 220, 116, { templateRole: "status" }),
        createNode("HyIndustrialRegionPanel", "Main Region", "#2f93ff", 92, 372, 640, 220, { templateRole: "layout" }),
        createNode("HyIndustrialSideStatusPanel", "Side Summary", "#42d0c4", 1460, 172, 320, 320, { templateRole: "summary" }),
        createNode("IndustrialSummaryStrip", "Bottom Summary", "#2563eb", 96, 914, 720, 88, { templateRole: "summary" })
    ]
}

function rebuildActionsFromModels(actionModels, fallbackActions) {
    if (!actionModels || actionModels.length === 0) {
        return fallbackActions || ({})
    }

    var actionMap = {}
    for (var i = 0; i < actionModels.length; ++i) {
        var actionModel = actionModels[i]
        if (!actionModel || !actionModel.trigger || actionModel.enabled === false) {
            continue
        }

        if (!actionMap[actionModel.trigger]) {
            actionMap[actionModel.trigger] = []
        }

        var actionSpec = Object.assign({}, actionModel.parameters || {})
        if (actionModel.type && actionModel.type.length > 0) {
            actionSpec.type = actionModel.type
        }
        actionMap[actionModel.trigger].push(actionSpec)
    }
    return actionMap
}
