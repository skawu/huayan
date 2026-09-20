pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// @brief 组件库面板 — 列出 WidgetMetaRegistry 中所有控件
///
/// 按分类浏览（数据展示 / 状态反馈 / 操作入口 / 工业设备）和搜索过滤。
/// 组件可拖拽到 DesignerCanvasPanel 的 DropArea 上创建新实例，
/// 也可双击以默认位置插入。
import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    // ── 公共属性 ──
    /// widgetFactory.availableWidgets() 返回的完整列表 (QVariantList)
    property var allWidgets: typeof widgetFactory !== "undefined" && widgetFactory.availableWidgets
        ? widgetFactory.availableWidgets()
        : []

    property color panelColor: tokens.pageSurfaceDeep
    property color panelAltColor: tokens.pageSurfaceDeep
    property color panelSoftColor: tokens.pageSurfaceRaised
    property color borderColor: tokens.pageSurfacePanelRaised
    property color accentColor: tokens.pageAccentStrong
    property color accentSoftColor: tokens.colorBgPanelAlt
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color highlightColor: tokens.colorAccent
    property string headingFont: "Segoe UI"
    property string bodyFont: "Segoe UI"
    property string monoFont: "Cascadia Mono"

    // ── WidgetMeta 分类常量 ──
    readonly property var categories: [
        { key: "all",           label: "全部" },
        { key: "数据展示",      label: "数据展示" },
        { key: "状态反馈",      label: "状态反馈" },
        { key: "操作入口",      label: "操作入口" },
        { key: "工业设备",      label: "工业设备" }
    ]

    /// 分类颜色映射
    function categoryColor(cat) {
        switch (cat) {
        case "数据展示":   return tokens.pageAccentPrimary
        case "状态反馈":   return tokens.pageWarningSoft
        case "操作入口":   return tokens.pageAccentStrong
        case "工业设备":   return tokens.chartSeries7
        default:           return root.accentColor
        }
    }

    function categoryBgColor(cat) {
        switch (cat) {
        case "数据展示":   return Qt.rgba(0.3, 0.67, 0.97, 0.15)
        case "状态反馈":   return Qt.rgba(0.99, 0.77, 0.10, 0.15)
        case "操作入口":   return Qt.rgba(0.13, 0.78, 0.59, 0.15)
        case "工业设备":   return Qt.rgba(0.6, 0.4, 1.0, 0.15)
        default:           return Qt.rgba(0.13, 0.78, 0.59, 0.15)
        }
    }

    /// 分类首字母缩写
    function categoryInitial(cat) {
        switch (cat) {
        case "数据展示":   return "D"
        case "状态反馈":   return "S"
        case "操作入口":   return "O"
        case "工业设备":   return "E"
        default:           return "W"
        }
    }

    // ── 过滤后模型 ──
    property var filteredModel: []

    // ── 状态 ──
    property string searchText: ""
    property string activeCategory: "all"

    /// 通过 doubleClicked(widgetType, displayName) 通知父级双击插入
    signal doubleClicked(string widgetType, string displayName)

    // ── 过滤逻辑 ──
    function updateFilter() {
        var result = []
        var source = root.allWidgets
        if (!source || source.length === 0) {
            root.filteredModel = []
            return
        }
        for (var i = 0; i < source.length; i++) {
            var entry = source[i]
            var name = entry.displayName || entry.type || ""
            var typeStr = entry.type || ""
            var cat = entry.category || ""
            var qmlName = entry.qmlTypeName || ""
            var desc = name

            var matchSearch = root.searchText.length === 0
                || name.toLowerCase().indexOf(root.searchText.toLowerCase()) >= 0
                || typeStr.toLowerCase().indexOf(root.searchText.toLowerCase()) >= 0
                || cat.indexOf(root.searchText) >= 0
                || qmlName.toLowerCase().indexOf(root.searchText.toLowerCase()) >= 0
            var matchCategory = root.activeCategory === "all" || cat === root.activeCategory
            if (matchSearch && matchCategory) {
                result.push(entry)
            }
        }
        root.filteredModel = result
    }

    function reloadWidgets() {
        root.allWidgets = typeof widgetFactory !== "undefined" && widgetFactory.availableWidgets
            ? widgetFactory.availableWidgets()
            : []
        root.updateFilter()
    }

    Component.onCompleted: root.updateFilter()

    onSearchTextChanged: root.updateFilter()
    onActiveCategoryChanged: root.updateFilter()
    onAllWidgetsChanged: root.updateFilter()

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        // ── 搜索框 ──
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
                        text: "搜索组件..."
                        color: root.mutedInkColor
                        font: parent.font
                        elide: Text.ElideRight
                    }
                }
            }
        }

        // ── 分类按钮 ──
        RowLayout {
            Layout.fillWidth: true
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
                        color: root.activeCategory === modelData.key ? root.accentColor : root.mutedInkColor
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

        // ── 分隔线 + 计数 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: root.borderColor
            }

            Text {
                text: root.filteredModel.length + " 个组件"
                color: root.mutedInkColor
                font.pixelSize: 9
                font.family: root.bodyFont
            }
        }

        // ── 组件列表 ──
        ListView {
            id: libraryList
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: root.filteredModel
            spacing: 4
            clip: true

            delegate: Rectangle {
                required property var modelData
                required property int index
                width: ListView.view.width
                implicitHeight: 52
                radius: 6
                color: root.panelAltColor
                border.width: 1
                border.color: root.borderColor

                // ── 拖拽支持 ──
                Drag.active: dragHandler.active
                Drag.hotSpot.x: 80
                Drag.hotSpot.y: 26
                Drag.keys: ["application/x-widget-component"]
                Drag.supportedActions: Qt.CopyAction

                DragHandler {
                    id: dragHandler
                    target: null
                    onActiveChanged: {
                        if (active) {
                            var widgetInfo = {
                                type: modelData.type || "",
                                displayName: modelData.displayName || modelData.type || "",
                                category: modelData.category || "",
                                qmlTypeName: modelData.qmlTypeName || modelData.type || "",
                                name: modelData.type || "",
                                defaultProperties: modelData.defaultProperties || {}
                            }
                            parent.Drag.mimeData = {
                                "application/x-widget-component": JSON.stringify(widgetInfo)
                            }
                            parent.Drag.start()
                        }
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 8

                    // 类型图标
                    Rectangle {
                        implicitWidth: 28
                        implicitHeight: 28
                        radius: 6
                        color: categoryBgColor(modelData.category || "")

                        Text {
                            anchors.centerIn: parent
                            text: categoryInitial(modelData.category || "")
                            color: categoryColor(modelData.category || "")
                            font.pixelSize: 12
                            font.bold: true
                            font.family: root.monoFont
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            text: modelData.displayName || modelData.type || ""
                            color: root.inkColor
                            font.pixelSize: 11
                            font.bold: true
                            font.family: root.bodyFont
                        }

                        Text {
                            text: {
                                var cat = modelData.category || ""
                                var typeStr = modelData.type || ""
                                return cat + "  |  " + typeStr
                            }
                            color: root.mutedInkColor
                            font.pixelSize: 9
                            font.family: root.bodyFont
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        // 尺寸摘要
                        Text {
                            visible: modelData.defaultSize !== undefined
                            text: {
                                var w = modelData.defaultSize ? modelData.defaultSize.width : 0
                                var h = modelData.defaultSize ? modelData.defaultSize.height : 0
                                return Math.round(w) + " × " + Math.round(h)
                            }
                            color: Qt.rgba(0.5, 0.7, 0.9, 0.5)
                            font.pixelSize: 8
                            font.family: root.monoFont
                        }
                    }

                    // 拖拽提示
                    Rectangle {
                        implicitWidth: 20
                        implicitHeight: 20
                        radius: 4
                        color: Qt.rgba(1, 1, 1, 0.03)

                        Text {
                            anchors.centerIn: parent
                            text: "⠿"
                            color: root.mutedInkColor
                            font.pixelSize: 10
                        }
                    }
                }

                // 双击插入
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.OpenHandCursor
                    onDoubleClicked: {
                        root.doubleClicked(
                            modelData.type || "",
                            modelData.displayName || modelData.type || ""
                        )
                    }
                }
            }

            ScrollBar.vertical: ScrollBar {
                active: true
                policy: ScrollBar.AsNeeded
            }

            // 空结果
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
                        text: "widgetFactory 不可用"
                        color: Qt.rgba(1, 0.5, 0.3, 0.6)
                        font.pixelSize: 9
                        font.family: root.bodyFont
                    }
                }
            }
        }
    }
}
