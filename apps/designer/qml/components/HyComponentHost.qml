pragma ComponentBehavior: Bound

import QtQuick
import "qrc:/apps/common/qml/components/presentation/HyModernPresentation.js" as ModernPresentation
import "qrc:/apps/common/qml/components/display" as ModernDisplay
import "qrc:/apps/common/qml/components/status" as ModernStatus
import QtQuick.Controls
import Huayan.DesignSystem 1.0

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: host

    property var componentMetadata: ({})
    property var componentProperties: ({})
    property var theme: null
    property bool selected: false
    property color fallbackFill: tokens.colorAccent
    property string componentKind: ""
    // #1177 阶段 C：live 预览开关。由画布在「真实接入」(REAL) 模式下置 true，
    // 此时加载 Designer 侧已做 live-tag 绑定的运行态变体（复用 tagManager + bindingModels），
    // 使画布资产组件显示真实标签值，而非设计态静态预览。
    property bool livePreview: false
    property bool offlinePreview: false
    // Asset cards are type previews, not placed instances with actual bindings.
    property bool showBindingBadge: true

    // 绑定可见化：用户点击图元上的绑定徽标，跳到绑定检查器查看/修改来源。
    signal bindingBadgeClicked()

    readonly property int bindingCount: {
        const bms = (componentMetadata && componentMetadata.bindingModels)
                  ? componentMetadata.bindingModels : []
        return bms.length
    }

    // 用户语言绑定摘要：画布不展示内部 id，只显示“属性 ← 点位”，鼠标悬停即可核对。
    readonly property string bindingSummary: {
        const bms = (componentMetadata && componentMetadata.bindingModels)
                  ? componentMetadata.bindingModels : []
        const lines = []
        for (let i = 0; i < bms.length && i < 6; ++i) {
            const bm = bms[i] || {}
            const property = String(bm.targetProperty || bm.property || "属性")
            const source = String(bm.sourceRef || bm.source || bm.tag || "未指定点位")
            const path = String(bm.sourcePath || "")
            lines.push(property + " ← " + source + (path && path !== "value" ? "." + path : ""))
        }
        if (bms.length > 6) lines.push("另有 " + (bms.length - 6) + " 条绑定")
        return lines.join("\n")
    }

    readonly property string runtimeEntry: componentMetadata && componentMetadata.runtimeEntry
                                         ? String(componentMetadata.runtimeEntry)
                                         : ""
    readonly property string designerEntry: (componentMetadata && componentMetadata.designerEntryUri)
                                          ? String(componentMetadata.designerEntryUri)
                                          : (componentMetadata && componentMetadata.runtimeEntry
                                             ? String(componentMetadata.runtimeEntry)
                                             : "")
    // Designer 侧已做 live-tag 绑定的运行态变体（按资产 componentType 映射）。
    // 这些变体经 tagManager 订阅真实/模拟标签值（pressure/flow_rate/motor_status 等），
    // 与设计态 Preview 变体区分开，避免把原型误当真实运行。
    readonly property string liveSource: {
        const kind = (componentMetadata && componentMetadata.type)
                     ? String(componentMetadata.type) : ""
        if (kind === "IndustrialPump")
            return "huayan/runtime/components/HyIndustrialPumpRuntime.qml"
        if (kind === "IndustrialMetricCard")
            return "apps/designer/qml/components/industrial/HyIndustrialMetricCardRuntime.qml"
        if (kind === "IndustrialStatusLight")
            return "huayan/runtime/components/HyIndustrialStatusLightRuntime.qml"
        if (kind === "IndustrialLabeledValue")
            return "apps/designer/qml/components/industrial/HyIndustrialLabeledValueRuntime.qml"
        return ""
    }
    // 修复双重 qrc:/ 前缀：designerEntryUri 已含 qrc:/ 前缀，叠加会导致
    // `qrc:/qrc:/huayan/...` 加载失败。兼容两种写法（带/不带前缀）。
    // live 模式下优先用 liveSource（按 type 映射的 Designer 运行态变体）。
    readonly property string effectiveSource: (!host.offlinePreview && host.livePreview && host.liveSource.length > 0)
                                            ? ("qrc:/" + host.liveSource)
                                            : (designerEntry.length > 0
                                               ? (designerEntry.startsWith("qrc:/")
                                                  ? designerEntry
                                                  : ("qrc:/" + designerEntry))
                                               : "")
    property bool previewInterfaceInvalid: false
    readonly property bool ready: componentLoader.status === Loader.Ready && componentLoader.item !== null
                                  && !host.previewInterfaceInvalid
    readonly property bool previewFailed: host.effectiveSource.length === 0 || componentLoader.status === Loader.Error
                                          || host.previewInterfaceInvalid

    function applyPropertyMap(target, propertyMap) {
        if (!target || !propertyMap) {
            return
        }

        for (let key in propertyMap) {
            // Provenance is authority metadata, not a visual widget property.
            if (key === "provenance") continue
            try {
                target[key] = propertyMap[key]
            } catch (error) {
                console.warn("HyComponentHost apply property failed", key, error)
            }
        }
        // 通用属性透传：propertyMap 已是规范词汇（bindableProperties），
        // 预览组件现已对齐规范名（dischargePressure/flowRate/...），
        // 首循环 target[key]=propertyMap[key] 即直接落到对应属性。
        // 仅保留跨组件共享的映射：label->title，state->status/on。
        const p = propertyMap
        try {
            if (p.label !== undefined && !("title" in p)) target.title = String(p.label)
            if (p.state !== undefined && (!host.componentMetadata
                    || host.componentMetadata.type !== "IndustrialStatusLight")) {
                target.status = String(p.state)
                target.on = true
            }
        } catch (e) { /* 预览组件未声明该属性时保持默认 */ }
    }

    // Loader.item is only an Item. Verify the actual installed concrete
    // preview base classes, which declare the modern presentation contract.
    function matchesModernPreview(target: Item, modern: var): bool {
        if (modern.type === "IndustrialMetricReadout") {
            const concrete = target as ModernDisplay.HyIndustrialMetricReadout
            return concrete !== null && concrete.modernPresentationKind === "metric-readout"
        }
        if (modern.type === "IndustrialStateBadge") {
            const concrete = target as ModernStatus.HyIndustrialStateBadge
            return concrete !== null && concrete.modernPresentationKind === "state-badge"
        }
        return false
    }

    function syncLoadedItem() {
        const item = componentLoader.item as Item
        if (!item) {
            host.previewInterfaceInvalid = false
            return
        }
        item.x = 0
        item.y = 0
        item.width = host.width
        item.height = host.height
        if ("theme" in item) {
            applyPropertyMap(item, {theme: host.theme})
        }
        const type = String((host.componentMetadata || {}).type || "")
        const props = host.componentProperties || {}
        if (type === "IndustrialPump" || type === "IndustrialValve" || type === "IndustrialTank") {
            const fields = ["isRunning", "hasAlarm", "openPercent", "level", "temperature", "capacity", "dischargePressure", "flowRate", "rpm", "valveOpening"]
            for (const key of fields) {
                if (!(key in props) && key in item) item[key] = undefined
            }
            const resets = {currentState: -1, tagFreshness: "", tagConnectivity: ""}
            for (const key in resets) {
                if (!(key in props) && key in item) item[key] = resets[key]
            }
        }
        if (type === "IndustrialStatusLight") {
            // The explicit current state is authoritative in design preview.
            // Removing a property must not retain the previous item's value.
            const resets = {state: undefined, status: "unknown", on: false, tagFreshness: "", tagConnectivity: ""}
            for (const key in resets) {
                if (!(key in props) && key in item) item[key] = resets[key]
            }
        }
        const metadata = host.componentMetadata || {}
        const modern = ModernPresentation.identity(type, metadata.assetId || metadata.id)
        host.previewInterfaceInvalid = !!modern && (
            type !== modern.type || String(metadata.assetId || metadata.id || "") !== modern.id
            || String(metadata.sourceVersion || "") !== modern.version
            || String(metadata.designerEntryUri || "") !== modern.designer
            || String(metadata.runtimeEntryUri || "") !== modern.runtime
            || !host.matchesModernPreview(item, modern))
        if (modern) {
            // The installed concrete preview provides these capabilities;
            // QtQuick.Item itself does not declare them. Fail closed for a
            // mismatched loaded component and use the existing dynamic
            // property-map boundary only after verifying its capabilities.
            if (host.previewInterfaceInvalid) {
                console.warn("HyComponentHost: invalid modern presentation preview interface")
                return
            }
            if (ModernPresentation.safeProperties(modern, host.componentProperties)) {
                const configured = host.componentProperties || {}
                // A reused Loader must not retain a former configured value.
                const resets = modern.type === "IndustrialMetricReadout"
                    ? { value: undefined, status: undefined, title: "指标读数", unit: "", appearancePalette: "graphite" }
                    : { state: undefined, label: "设备状态", showLabel: true, appearancePalette: "graphite" }
                for (const key of Object.keys(resets)) if (!(key in configured) && key in item) item[key] = resets[key]
                applyPropertyMap(item, configured)
                applyPropertyMap(item, {designPreview: true})
            } else {
                // Keep a visibly invalid design state instead of allowing
                // project properties to inject sample quality or preview mode.
                applyPropertyMap(item, {appearancePalette: "invalid", designPreview: true})
            }
        } else applyPropertyMap(item, host.componentProperties)
        if ("offlinePreview" in item)
            applyPropertyMap(item, {offlinePreview: host.offlinePreview})
        // Only pass a binding model when the concrete component declares
        // that capability. Its dynamic property is not part of QtQuick.Item.
        if (("bindingModels" in item) && host.componentMetadata) {
            const bindings = host.componentMetadata.bindingModels || []
            // Empty state-light bindings must be forwarded too: a reused
            // component must not retain a previous project's tag source.
            if (["IndustrialStatusLight", "IndustrialPump", "IndustrialValve", "IndustrialTank"].indexOf(type) >= 0 || bindings.length > 0)
                applyPropertyMap(item, {bindingModels: bindings})
        }
    }

    onComponentMetadataChanged: {
        if (host.previewInterfaceInvalid || (host.componentMetadata
                && (["IndustrialStatusLight", "IndustrialPump", "IndustrialValve", "IndustrialTank"].indexOf(host.componentMetadata.type) >= 0
                    || ModernPresentation.identity(host.componentMetadata.type, host.componentMetadata.assetId))))
            syncLoadedItem()
    }
    onOfflinePreviewChanged: syncLoadedItem()
    onComponentPropertiesChanged: syncLoadedItem()
    onThemeChanged: syncLoadedItem()
    onWidthChanged: syncLoadedItem()
    onHeightChanged: syncLoadedItem()

    Loader {
        id: componentLoader
        anchors.fill: parent
        active: host.effectiveSource.length > 0
        visible: !host.previewInterfaceInvalid
        source: host.effectiveSource
        asynchronous: false

        onLoaded: host.syncLoadedItem()
    }

    // 绑定徽标：只在该图元确有绑定时出现。显示数量而非内部 id，
    // 点击把用户带到绑定检查器（错误可理解且能定位）。
    Rectangle {
        z: 4
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 4
        width: 20
        height: 20
        radius: 10
        visible: host.showBindingBadge && host.bindingCount > 0
        color: HyTokens.brandPrimary
        border.width: 1
        border.color: HyTokens.surfacePanel
        ToolTip.visible: badgeMouse.containsMouse
        ToolTip.text: host.bindingSummary
        Text {
            anchors.centerIn: parent
            text: String(host.bindingCount)
            color: HyTokens.textOnAccent
            font.pixelSize: 10
            font.bold: true
        }
        MouseArea {
            id: badgeMouse
            anchors.fill: parent
            hoverEnabled: true
            onClicked: host.bindingBadgeClicked()
        }
    }

    // 组件未加载时的诚实错误态：浅底深字，明确告知用户预览不可用与组件类型，
    // 而不是用浅色文字配浅色底做出一块「看起来空白」的假组件（#1177 C6 白卡整改）。
    Rectangle {
        anchors.fill: parent
        visible: !host.ready
        radius: 10
        color: HyTokens.fillReadOnly
        border.width: 1
        border.color: HyTokens.borderStrong

        Column {
            anchors.centerIn: parent
            spacing: 4
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: String((host.componentMetadata && host.componentMetadata.type) || "工业组件")
                color: HyTokens.textPrimary
                font.pixelSize: 12
                font.bold: true
                font.family: HyTokens.fontFamily
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "预览未加载 · 检查资产入口"
                color: HyTokens.stateWarning
                font.pixelSize: 10
                font.family: HyTokens.fontFamily
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: host.selected
        color: "transparent"
        border.width: 2
        border.color: tokens.pageAccentPrimary
        radius: 14
    }
    // 设计态不显示 LIVE/MOCK 角标：顶栏已统一标明数据来源，图元上的调试角标
    // 既干扰阅读，又会在「数据源未连接」时自相矛盾。
}
