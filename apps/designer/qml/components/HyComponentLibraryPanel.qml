pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtCore

/// @brief 组件库面板 — 支持 WidgetMetaRegistry 与工业资产组件目录
///
/// 组件来源优先级：
/// 1. assetComponents：来自 DesignerAssetCatalogSnapshot.components 的资产组件投影；
/// 2. widgetFactory.availableWidgets()：现有 WidgetMetaRegistry 组件目录。
///
/// 这样可以在不破坏现有拖拽组件库的前提下，逐步迁移为资产驱动。
import Huayan.DesignSystem 1.0
Item {
    id: root

    property var assetComponents: []
    property var assetKits: []
    property bool compact: false
    property bool kitsExpanded: !compact
    signal placementRequested(var widgetInfo)
    property var kitModel: []
    function reloadKits() { root.kitModel = (root.assetKits || []).map(root.normalizeAssetKit) }
    onAssetKitsChanged: root.reloadKits()
    property var allWidgets: root.effectiveWidgets()
    // 最近使用组件是 UI 效率偏好，不是资产事实源；持久化到 Settings，排序只影响展示。
    property var recentComponentIds: []
    Settings {
        category: "Designer.ComponentLibrary"
        property alias recentComponentIds: root.recentComponentIds
    }
    function noteRecentComponent(id) {
        const key = String(id || "")
        if (!key) return
        const next = (root.recentComponentIds || []).filter(function (v) { return String(v) !== key })
        next.unshift(key)
        root.recentComponentIds = next.slice(0, 8)
    }
    function recentRank(id) {
        const idx = (root.recentComponentIds || []).indexOf(String(id || ""))
        return idx < 0 ? 999 : idx
    }

    // #1177 B5/C6：统一浅色设计系统（冻结 HyTokens），消除组件库深色与浅色应用壳混搭。
    property color panelColor: HyTokens.surfacePanel
    property color panelAltColor: HyTokens.surfacePanel
    property color panelSoftColor: HyTokens.surfacePanelAlt
    property color borderColor: HyTokens.borderSubtle
    property color accentColor: HyTokens.brandPrimary
    property color accentSoftColor: HyTokens.selectionBackground
    property color inkColor: HyTokens.textPrimary
    property color mutedInkColor: HyTokens.textSecondary
    property color highlightColor: HyTokens.brandPrimary
    property string headingFont: "Segoe UI"
    property string bodyFont: "Segoe UI"
    property string monoFont: "Cascadia Mono"

    readonly property var categories: [
        { key: "all",            label: "全部" },
        { key: "数据组件",       label: "数据组件" },
        { key: "设备组件",       label: "设备组件" },
        { key: "告警组件",       label: "告警组件" },
        { key: "趋势组件",       label: "趋势组件" },
        { key: "视频组件",       label: "视频组件" },
        { key: "数据展示",       label: "数据展示" },
        { key: "状态反馈",       label: "状态反馈" },
        { key: "操作入口",       label: "操作入口" },
        { key: "工业设备",       label: "工业设备" }
    ]

    function normalizeAssetComponent(entry) {
        if (!entry)
            return ({})

        return {
            id: entry.id || entry.assetId || entry.type || "",
            assetId: entry.id || entry.assetId || "",
            type: entry.type || entry.qmlTypeName || entry.id || "",
            displayName: entry.name || entry.displayName || entry.type || entry.id || "未命名组件",
            category: entry.category || "工业资产",
            description: entry.description || "",
            qmlTypeName: entry.qmlTypeName || entry.type || "",
            runtimeEntryUri: entry.runtimeEntryUri || "",
            designerEntryUri: entry.designerEntryUri || "",
            defaultSize: {
                width: entry.defaultWidth || (entry.defaultSize ? entry.defaultSize.width : 160) || 160,
                height: entry.defaultHeight || (entry.defaultSize ? entry.defaultSize.height : 100) || 100
            },
            defaultProperties: entry.defaultProperties || {},
            bindingModels: entry.bindingModels || [],
            // #1177 版本化模板：把类型版本一并带入落位流程，使画布实例记录 sourceVersion（版本钉定/变更影响）。
            version: entry.version || "",
            // 安装资产与工程内用户类型的版本语义不同，来源随实例落位一并传递。
            catalogSource: entry.catalogSource || "",
            fromAssetCatalog: true
        }
    }

    function normalizeAssetKit(entry) {
        entry = entry || {}
        return {
            id: entry.id || "",
            name: entry.name || entry.id || "未命名套件",
            displayName: entry.name || entry.id || "未命名套件",
            version: entry.version || "",
            scenario: entry.scenario || "",
            description: entry.description || "",
            componentIds: entry.componentIds || [],
            componentVersions: entry.componentVersions || [],
            // Kit 层级语义（§16.4）：随包标签/告警/趋势模板必须随拖放载荷进入画布，
            // 否则 Kit 在交互层再次退化成平铺组件清单。
            tagTemplates: entry.tagTemplates || [],
            alarmRules: entry.alarmRules || [],
            trendConfigs: entry.trendConfigs || [],
            fromAssetKit: true
        }
    }

    function effectiveWidgets() {
        if (root.assetComponents && root.assetComponents.length > 0) {
            var assetResult = []
            for (var i = 0; i < root.assetComponents.length; ++i)
                assetResult.push(root.normalizeAssetComponent(root.assetComponents[i]))
            return assetResult
        }

        return typeof widgetFactory !== "undefined" && widgetFactory.availableWidgets
            ? widgetFactory.availableWidgets()
            : []
    }

    function categoryColor(cat) {
        switch (cat) {
        case "数据组件":
        case "数据展示":   return HyTokens.brandPrimary
        case "状态反馈":   return HyTokens.stateWarning
        case "操作入口":   return HyTokens.brandPrimary
        case "设备组件":
        case "工业设备":   return HyTokens.stateSimulated
        case "告警组件":   return HyTokens.stateCritical
        case "趋势组件":   return HyTokens.stateUncertain
        case "视频组件":   return HyTokens.stateGood
        default:           return root.accentColor
        }
    }

    function categoryBgColor(cat) {
        switch (cat) {
        case "数据组件":
        case "数据展示":   return Qt.rgba(0.3, 0.67, 0.97, 0.15)
        case "状态反馈":   return Qt.rgba(0.99, 0.77, 0.10, 0.15)
        case "操作入口":   return Qt.rgba(0.13, 0.78, 0.59, 0.15)
        case "设备组件":
        case "工业设备":   return Qt.rgba(0.6, 0.4, 1.0, 0.15)
        case "告警组件":   return Qt.rgba(1.0, 0.35, 0.35, 0.15)
        case "趋势组件":   return Qt.rgba(0.18, 0.78, 1.0, 0.15)
        case "视频组件":   return Qt.rgba(0.3, 0.84, 0.64, 0.15)
        default:           return Qt.rgba(0.13, 0.78, 0.59, 0.15)
        }
    }

    function categoryInitial(cat) {
        switch (cat) {
        case "数据组件":
        case "数据展示":   return "D"
        case "状态反馈":   return "S"
        case "操作入口":   return "O"
        case "设备组件":
        case "工业设备":   return "E"
        case "告警组件":   return "A"
        case "趋势组件":   return "T"
        case "视频组件":   return "V"
        default:           return "W"
        }
    }

    function sizeSummary(entry) {
        if (entry.defaultSize) {
            var w = entry.defaultSize.width || entry.defaultSize.Width || 0
            var h = entry.defaultSize.height || entry.defaultSize.Height || 0
            return Math.round(w) + " × " + Math.round(h)
        }
        return ""
    }

    property var filteredModel: []
    property string searchText: ""
    property string activeCategory: "all"

    function componentPayload(entry) {
        return {
            id: entry.id || "", assetId: entry.assetId || "",
            type: entry.type || "", displayName: entry.displayName || entry.name || entry.type || "",
            category: entry.category || "", qmlTypeName: entry.qmlTypeName || entry.type || "",
            name: entry.type || "", description: entry.description || "",
            defaultSize: entry.defaultSize || { width: 160, height: 100 },
            designerEntryUri: entry.designerEntryUri || "", runtimeEntryUri: entry.runtimeEntryUri || "",
            defaultProperties: entry.defaultProperties || {}, bindingModels: entry.bindingModels || [],
            version: entry.version || "", catalogSource: entry.catalogSource || "",
            fromAssetCatalog: !!entry.fromAssetCatalog
        }
    }
    function kitPayload(entry) {
        const kit = root.normalizeAssetKit(entry)
        return Object.assign(kit, {
            fromAssetKit: true, kitId: kit.id, kitName: kit.displayName
        })
    }
    signal doubleClicked(string widgetType, string displayName, var widgetInfo)
    signal kitDoubleClicked(var kitInfo)

    function updateFilter() {
        var result = []
        var source = root.allWidgets
        if (!source || source.length === 0) {
            root.filteredModel = []
            return
        }
        for (var i = 0; i < source.length; i++) {
            var entry = source[i]
            var name = entry.displayName || entry.name || entry.type || ""
            var typeStr = entry.type || ""
            var cat = entry.category || ""
            var qmlName = entry.qmlTypeName || entry.type || ""
            var desc = entry.description || ""

            var query = root.searchText.toLowerCase()
            var matchSearch = root.searchText.length === 0
                || name.toLowerCase().indexOf(query) >= 0
                || typeStr.toLowerCase().indexOf(query) >= 0
                || desc.toLowerCase().indexOf(query) >= 0
                || cat.indexOf(root.searchText) >= 0
                || qmlName.toLowerCase().indexOf(query) >= 0
            var matchCategory = root.activeCategory === "all" || cat === root.activeCategory
            if (matchSearch && matchCategory) {
                result.push(entry)
            }
        }
        // 无搜索词时把最近使用组件前置；有搜索词时保持名称/描述匹配顺序，不干扰相关性。
        if (root.searchText.length === 0 && (root.recentComponentIds || []).length > 0) {
            result.sort(function (a, b) {
                return root.recentRank(a.id || a.type) - root.recentRank(b.id || b.type)
            })
        }
        root.filteredModel = result
    }

    function reloadWidgets() {
        root.allWidgets = root.effectiveWidgets()
        if (root.reloadKits) root.reloadKits()
        root.updateFilter()
    }

    Component.onCompleted: root.reloadWidgets()

    onSearchTextChanged: root.updateFilter()
    onActiveCategoryChanged: root.updateFilter()
    onAssetComponentsChanged: root.reloadWidgets()
    onAllWidgetsChanged: root.updateFilter()
    onRecentComponentIdsChanged: root.updateFilter()

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 30
            radius: 6
            color: root.panelAltColor
            border.width: 1
            border.color: root.borderColor

            RowLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 6

                Text {
                    text: "🔍"
                    color: root.mutedInkColor
                    font.pixelSize: 11
                }

                TextInput {
                    id: searchInput
                    Layout.fillWidth: true
                    color: root.inkColor
                    font.pixelSize: 11
                    font.family: root.bodyFont
                    clip: true
                    selectByMouse: true

                    onTextChanged: root.searchText = text

                    Text {
                        anchors.fill: parent
                        visible: parent.text.length === 0
                        text: "搜索组件 / 资产..."
                        color: root.mutedInkColor
                        font: parent.font
                        elide: Text.ElideRight
                    }
                }
            }
        }

        ComboBox {
            Layout.fillWidth: true
            visible: root.compact
            model: root.categories
            textRole: "label"
            currentIndex: root.categories.findIndex(function(c) { return c.key === root.activeCategory })
            onActivated: function(index) {
                if (index >= 0) root.activeCategory = root.categories[index].key
            }
        }
        RowLayout {
            Layout.fillWidth: true
            visible: !root.compact
            spacing: 4

            Repeater {
                model: root.categories

                delegate: Rectangle {
                    required property var modelData
                    implicitWidth: categoryLabel.implicitWidth + 12
                    implicitHeight: 24
                    radius: 5
                    color: root.activeCategory === modelData.key ? root.accentSoftColor : "transparent"
                    border.width: 1
                    border.color: root.activeCategory === modelData.key ? root.accentColor : root.borderColor

                    Text {
                        id: categoryLabel
                        anchors.centerIn: parent
                        text: modelData.label
                        color: HyTokens.selectedForeground(root.activeCategory === modelData.key, root.activeCategory === modelData.key ? root.accentColor : root.mutedInkColor)
                        font.pixelSize: 10
                        font.family: root.bodyFont
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.activeCategory = modelData.key
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: root.borderColor
            }

            Text {
                text: root.filteredModel.length + (root.assetComponents && root.assetComponents.length > 0 ? " 个资产组件" : " 个组件")
                color: root.mutedInkColor
                font.pixelSize: 9
                font.family: root.bodyFont
            }
        }

        // ── 资产套件（Kit）：可复用的多组件分组，拖拽 / 双击整组落入画布 ──
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            spacing: 6
            Text {
                text: "资产套件"
                color: HyTokens.textSecondary
                font.family: root.bodyFont
                font.pixelSize: 11
                font.bold: true
            }
            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.borderColor }
            ToolButton {
                visible: root.compact && root.kitModel.length > 0
                text: root.kitsExpanded ? "收起" : "展开"
                onClicked: root.kitsExpanded = !root.kitsExpanded
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            visible: root.kitModel.length > 0 && (!root.compact || root.kitsExpanded)
            spacing: 4
            Repeater {
                model: root.kitModel
                delegate: Rectangle {
                    id: cardRoot
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: 56
                    radius: 8
                    color: HyTokens.fillReadOnly
                    border.color: HyTokens.borderSubtle
                    border.width: 1
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 2
                        RowLayout {
                            spacing: 6
                            Text {
                                text: modelData.displayName
                                color: HyTokens.textPrimary
                                font.family: root.bodyFont
                                font.pixelSize: 12
                                font.bold: true
                            }
                            Rectangle {
                                radius: 4
                                color: HyTokens.brandPrimary
                                implicitWidth: kitTag.width + 8
                                implicitHeight: 14
                                Text {
                                    id: kitTag
                                    anchors.centerIn: parent
                                    text: "套件"
                                    color: HyTokens.textOnAccent
                                    font.pixelSize: 8
                                    font.bold: true
                                    font.family: root.bodyFont
                                }
                            }
                            Text {
                                visible: (modelData.scenario || "").length > 0
                                text: modelData.scenario
                                color: HyTokens.textSecondary
                                font.family: root.bodyFont
                                font.pixelSize: 10
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: modelData.componentIds.length + " 组件"
                                color: HyTokens.textSecondary
                                font.family: root.bodyFont
                                font.pixelSize: 10
                            }
                        }
                        Text {
                            Layout.fillWidth: true
                            text: modelData.description || ""
                            color: HyTokens.textSecondary
                            font.family: root.bodyFont
                            font.pixelSize: 10
                            elide: Text.ElideRight
                        }
                    }
                    Drag.dragType: Drag.Automatic
                    Drag.supportedActions: Qt.CopyAction
                    Drag.mimeData: ({ "application/x-widget-component": JSON.stringify(root.kitPayload(modelData)) })
                    Drag.active: kitDragHandler.active
                    DragHandler { id: kitDragHandler; target: null; dragThreshold: 4 }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: if (root.compact) root.placementRequested(root.kitPayload(modelData))
                        onDoubleClicked: root.kitDoubleClicked(root.kitPayload(modelData))
                    }
                }
            }
        }

        ListView {
            id: libraryList
            objectName: "assetComponentList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 72
            model: root.filteredModel
            spacing: 4
            clip: true

            delegate: Rectangle {
                id: assetCard
                required property var modelData
                required property int index
                objectName: "assetCard_" + String(modelData.id || modelData.type || "")
                width: ListView.view.width
                height: 68
                implicitHeight: 68
                radius: 4
                color: assetCardArea.containsMouse ? root.panelSoftColor : root.panelAltColor
                border.width: 1
                // 资产条目默认使用中性边框；蓝框只表达真实的选中/放置准备态，
                // 避免整个工具箱每个条目都套蓝框造成视觉噪音。
                border.color: dragHandler.active ? root.accentColor : root.borderColor

                Drag.dragType: Drag.Automatic
                Drag.active: dragHandler.active
                Drag.hotSpot.x: width / 2
                Drag.hotSpot.y: height / 2
                Drag.supportedActions: Qt.CopyAction
                Drag.mimeData: ({ "application/x-widget-component": JSON.stringify(root.componentPayload(modelData)) })
                DragHandler { id: dragHandler; target: null; dragThreshold: 4 }

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 8

                    Rectangle {
                        id: thumbnail
                        Layout.preferredWidth: 58
                        Layout.preferredHeight: 46
                        radius: 4
                        clip: true
                        color: root.panelSoftColor
                        // Render the real design component at its declared aspect ratio.
                        // A ready outer Loader does not imply the inner asset loaded.
                        readonly property real naturalWidth: {
                            const v = Number((assetCard.modelData.defaultSize || {}).width)
                            return isFinite(v) && v > 0 ? v : 160
                        }
                        readonly property real naturalHeight: {
                            const v = Number((assetCard.modelData.defaultSize || {}).height)
                            return isFinite(v) && v > 0 ? v : 100
                        }
                        readonly property real previewFactor: Math.min(1, 400 / naturalWidth, 300 / naturalHeight)
                        readonly property HyComponentHost previewHost: thumbnailLoader.item as HyComponentHost
                        readonly property bool previewReady: thumbnailLoader.status === Loader.Ready
                            && !!thumbnail.previewHost && thumbnail.previewHost.ready
                        Loader {
                            id: thumbnailLoader
                            anchors.centerIn: parent
                            width: thumbnail.naturalWidth * thumbnail.previewFactor
                            height: thumbnail.naturalHeight * thumbnail.previewFactor
                            scale: Math.min((thumbnail.width - 4) / width, (thumbnail.height - 4) / height)
                            active: !!assetCard.modelData.designerEntryUri
                            visible: thumbnail.previewReady
                            asynchronous: true
                            sourceComponent: Component {
                                HyComponentHost {
                                    livePreview: false
                                    showBindingBadge: false
                                    componentMetadata: root.componentPayload(assetCard.modelData)
                                    componentProperties: assetCard.modelData.defaultProperties || ({})
                                }
                            }
                        }
                        Text {
                            anchors.centerIn: parent
                            width: parent.width - 4
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            visible: !thumbnail.previewReady
                            text: !thumbnailLoader.active ? "无预览"
                                : (thumbnailLoader.status === Loader.Error
                                   || (!!thumbnail.previewHost && thumbnail.previewHost.previewFailed))
                                    ? "预览不可用" : "预览加载中"
                            color: root.mutedInkColor
                            font.pixelSize: HyTokens.fontSizeCaption
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            Text {
                                Layout.fillWidth: true
                                text: modelData.displayName || modelData.name || modelData.type || ""
                                color: root.inkColor
                                font.pixelSize: 11
                                font.bold: true
                                font.family: root.bodyFont
                                elide: Text.ElideRight
                            }

                            Text {
                                visible: !!modelData.fromAssetCatalog
                                text: "资产"
                                color: root.accentColor
                                font.pixelSize: 8
                                font.bold: true
                                font.family: root.monoFont
                            }
                        }

                        Text {
                            text: {
                                var cat = modelData.category || ""
                                var typeStr = modelData.type || ""
                                return root.compact ? cat : cat + "  |  " + typeStr
                            }
                            color: root.mutedInkColor
                            font.pixelSize: 9
                            font.family: root.bodyFont
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        Text {
                            text: sizeSummary(modelData)
                            visible: text.length > 0
                            color: HyTokens.borderSubtle
                            font.pixelSize: 8
                            font.family: root.monoFont
                        }
                    }

                    Rectangle {
                        visible: !root.compact
                        implicitWidth: 20
                        implicitHeight: 20
                        radius: 4
                        color: HyTokens.surfacePanelAlt

                        Text {
                            anchors.centerIn: parent
                            text: "⠿"
                            color: root.mutedInkColor
                            font.pixelSize: 10
                        }
                    }
                }

                MouseArea {
                    id: assetCardArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.OpenHandCursor
                    onClicked: if (root.compact) root.placementRequested(root.componentPayload(modelData))
                    onDoubleClicked: {
                        const info = root.componentPayload(modelData)
                        // 只在放置动作完成后记录：点击时重排会销毁正在被点击的 delegate，
                        // 中断放置请求（UiCanvasJourney 实测回归）。
                        root.noteRecentComponent(modelData.id || modelData.type)
                        root.doubleClicked(info.type, info.displayName, info)
                    }
                }
            }

            ScrollBar.vertical: ScrollBar {
                active: true
                policy: ScrollBar.AsNeeded
            }

            Rectangle {
                anchors.fill: parent
                visible: root.filteredModel.length === 0
                color: "transparent"

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 8

                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: root.searchText.length > 0 ? "无匹配组件" : "暂无可用组件"
                        color: root.mutedInkColor
                        font.pixelSize: 11
                        font.family: root.bodyFont
                    }

                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        visible: root.allWidgets.length === 0 && root.searchText.length === 0
                        text: "未接入 assetComponents 或 widgetFactory"
                        color: HyTokens.stateWarning
                        font.pixelSize: 9
                        font.family: root.bodyFont
                    }
                }
            }
        }
    }
}
