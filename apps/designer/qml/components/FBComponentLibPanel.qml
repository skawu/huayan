pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// @brief 功能块组件库面板
///
/// 在 FB Editor 模式下显示功能块组件分类列表。
/// 支持按类别浏览（BasicFB / CompositeFB / SIFB）和搜索过滤。
/// 组件可拖拽到 FBCanvasItem 上创建新实例。
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    // ── 公共属性 ──
    property var controller: null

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

    // ── 内置组件库 ──
    // 每个 entry: { name, fbType, category, label, eventInputs, eventOutputs, dataInputs, dataOutputs, description }
    property var libraryModel: [
        // ── Basic Function Blocks ──
        { name: "E_CYCLE", fbType: "BASIC", category: "basic", label: "循环事件", description: "周期性触发事件输出",
          eventInputs: [{name:"START", isInput:true},{name:"STOP", isInput:true}],
          eventOutputs: [{name:"EO", isInput:false}],
          dataInputs: [{name:"DT", dataType:"TIME", isInput:true}],
          dataOutputs: [{name:"EOT", dataType:"TIME", isInput:false}] },

        { name: "E_DELAY", fbType: "BASIC", category: "basic", label: "延迟事件", description: "事件输入后延时触发输出",
          eventInputs: [{name:"EI", isInput:true}],
          eventOutputs: [{name:"EO", isInput:false}],
          dataInputs: [{name:"DT", dataType:"TIME", isInput:true}],
          dataOutputs: [{name:"EOT", dataType:"TIME", isInput:false}] },

        { name: "E_PERMIT", fbType: "BASIC", category: "basic", label: "事件许可", description: "条件许可事件通过",
          eventInputs: [{name:"EI", isInput:true},{name:"PERMIT", isInput:true}],
          eventOutputs: [{name:"EO", isInput:false}],
          dataInputs: [{name:"PERMIT_VALUE", dataType:"BOOL", isInput:true}],
          dataOutputs: [] },

        { name: "R_TRIG", fbType: "BASIC", category: "basic", label: "上升沿检测", description: "检测信号上升沿",
          eventInputs: [{name:"EI", isInput:true}],
          eventOutputs: [{name:"EO", isInput:false}],
          dataInputs: [{name:"QI", dataType:"BOOL", isInput:true}],
          dataOutputs: [{name:"QO", dataType:"BOOL", isInput:false}] },

        { name: "F_TRIG", fbType: "BASIC", category: "basic", label: "下降沿检测", description: "检测信号下降沿",
          eventInputs: [{name:"EI", isInput:true}],
          eventOutputs: [{name:"EO", isInput:false}],
          dataInputs: [{name:"QI", dataType:"BOOL", isInput:true}],
          dataOutputs: [{name:"QO", dataType:"BOOL", isInput:false}] },

        { name: "SR", fbType: "BASIC", category: "basic", label: "置位优先触发器", description: "置位优先 RS 触发器",
          eventInputs: [{name:"EI", isInput:true}],
          eventOutputs: [{name:"EO", isInput:false}],
          dataInputs: [{name:"S1", dataType:"BOOL", isInput:true},{name:"R", dataType:"BOOL", isInput:true}],
          dataOutputs: [{name:"Q1", dataType:"BOOL", isInput:false}] },

        { name: "RS", fbType: "BASIC", category: "basic", label: "复位优先触发器", description: "复位优先 RS 触发器",
          eventInputs: [{name:"EI", isInput:true}],
          eventOutputs: [{name:"EO", isInput:false}],
          dataInputs: [{name:"S", dataType:"BOOL", isInput:true},{name:"R1", dataType:"BOOL", isInput:true}],
          dataOutputs: [{name:"Q1", dataType:"BOOL", isInput:false}] },

        // ── Composite Function Blocks ──
        { name: "PID", fbType: "COMPOSITE", category: "composite", label: "PID 控制器", description: "比例积分微分控制器",
          eventInputs: [{name:"EI", isInput:true}],
          eventOutputs: [{name:"EO", isInput:false}],
          dataInputs: [{name:"PV", dataType:"REAL", isInput:true},{name:"SP", dataType:"REAL", isInput:true},{name:"KP", dataType:"REAL", isInput:true},{name:"KI", dataType:"REAL", isInput:true},{name:"KD", dataType:"REAL", isInput:true}],
          dataOutputs: [{name:"OUT", dataType:"REAL", isInput:false}] },

        { name: "MUX", fbType: "COMPOSITE", category: "composite", label: "多路选择器", description: "多路输入信号选择输出",
          eventInputs: [{name:"EI", isInput:true}],
          eventOutputs: [{name:"EO", isInput:false}],
          dataInputs: [{name:"K", dataType:"INT", isInput:true},{name:"IN1", dataType:"REAL", isInput:true},{name:"IN2", dataType:"REAL", isInput:true},{name:"IN3", dataType:"REAL", isInput:true},{name:"IN4", dataType:"REAL", isInput:true}],
          dataOutputs: [{name:"OUT", dataType:"REAL", isInput:false}] },

        // ── Service Interface Function Blocks ──
        { name: "MODBUS_CLIENT", fbType: "SERVICE_INTERFACE", category: "sifb", label: "Modbus 客户端", description: "Modbus 协议客户端适配器",
          eventInputs: [{name:"REQ", isInput:true}],
          eventOutputs: [{name:"CNF", isInput:false}],
          dataInputs: [{name:"HOST", dataType:"STRING", isInput:true},{name:"PORT", dataType:"INT", isInput:true},{name:"UNIT_ID", dataType:"INT", isInput:true}],
          dataOutputs: [{name:"STATUS", dataType:"STRING", isInput:false},{name:"VALUE", dataType:"REAL", isInput:false}] },

        { name: "MQTT_CLIENT", fbType: "SERVICE_INTERFACE", category: "sifb", label: "MQTT 客户端", description: "MQTT 协议客户端适配器",
          eventInputs: [{name:"REQ", isInput:true},{name:"PUBLISH", isInput:true}],
          eventOutputs: [{name:"CNF", isInput:false},{name:"RECEIVE", isInput:false}],
          dataInputs: [{name:"BROKER", dataType:"STRING", isInput:true},{name:"TOPIC", dataType:"STRING", isInput:true},{name:"PAYLOAD", dataType:"STRING", isInput:true}],
          dataOutputs: [{name:"STATUS", dataType:"STRING", isInput:false},{name:"RECEIVED_TOPIC", dataType:"STRING", isInput:false},{name:"RECEIVED_PAYLOAD", dataType:"STRING", isInput:false}] },

        { name: "OPCUA_CLIENT", fbType: "SERVICE_INTERFACE", category: "sifb", label: "OPC UA 客户端", description: "OPC UA 协议客户端适配器",
          eventInputs: [{name:"REQ", isInput:true}],
          eventOutputs: [{name:"CNF", isInput:false}],
          dataInputs: [{name:"ENDPOINT", dataType:"STRING", isInput:true},{name:"NODE_ID", dataType:"STRING", isInput:true}],
          dataOutputs: [{name:"STATUS", dataType:"STRING", isInput:false},{name:"VALUE", dataType:"REAL", isInput:false}] },

        { name: "LOG_WRITER", fbType: "SERVICE_INTERFACE", category: "sifb", label: "日志写入器", description: "日志记录服务接口",
          eventInputs: [{name:"REQ", isInput:true}],
          eventOutputs: [{name:"CNF", isInput:false}],
          dataInputs: [{name:"MESSAGE", dataType:"STRING", isInput:true},{name:"LEVEL", dataType:"STRING", isInput:true}],
          dataOutputs: [{name:"STATUS", dataType:"STRING", isInput:false}] }
    ]

    // ── 搜索/分类过滤后模型 ──
    property var filteredModel: []

    // ── 状态 ──
    property string searchText: ""
    property string activeCategory: "all"  // "all" | "basic" | "composite" | "sifb"

    // ── 过滤逻辑 ──
    function updateFilter() {
        var result = []
        for (var i = 0; i < root.libraryModel.length; i++) {
            var entry = root.libraryModel[i]
            var matchSearch = root.searchText.length === 0
                || entry.name.toLowerCase().indexOf(root.searchText.toLowerCase()) >= 0
                || entry.label.indexOf(root.searchText) >= 0
                || entry.description.indexOf(root.searchText) >= 0
            var matchCategory = root.activeCategory === "all" || entry.category === root.activeCategory
            if (matchSearch && matchCategory) {
                result.push(entry)
            }
        }
        root.filteredModel = result
    }

    color: root.panelColor
    border.width: 1
    border.color: root.borderColor
    radius: 8

    Component.onCompleted: root.updateFilter()

    onSearchTextChanged: root.updateFilter()
    onActiveCategoryChanged: root.updateFilter()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        // ── 标题 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                text: "◈"
                color: root.accentColor
                font.pixelSize: 14
            }

            Text {
                text: "功能块组件库"
                color: root.inkColor
                font.pixelSize: 13
                font.bold: true
                font.family: root.headingFont
                Layout.fillWidth: true
            }
        }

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
                        text: "搜索功能块..."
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
                model: [
                    { key: "all", label: "全部" },
                    { key: "basic", label: "基本" },
                    { key: "composite", label: "复合" },
                    { key: "sifb", label: "SIFB" }
                ]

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
                Drag.keys: ["application/x-fb-component"]
                Drag.supportedActions: Qt.CopyAction

                DragHandler {
                    id: dragHandler
                    target: null
                    onActiveChanged: {
                        if (active) {
                            // Serialize FB data as JSON drag payload
                            var fbInfo = {
                                name: modelData.name,
                                fbType: modelData.fbType,
                                category: modelData.category,
                                eventInputs: modelData.eventInputs,
                                eventOutputs: modelData.eventOutputs,
                                dataInputs: modelData.dataInputs,
                                dataOutputs: modelData.dataOutputs
                            }
                            parent.Drag.mimeData = {
                                "application/x-fb-component": JSON.stringify(fbInfo)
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
                        color: {
                            if (modelData.category === "basic") return Qt.rgba(0.13, 0.78, 0.59, 0.15)
                            if (modelData.category === "composite") return Qt.rgba(0.3, 0.6, 1.0, 0.15)
                            return Qt.rgba(0.6, 0.4, 1.0, 0.15)
                        }

                        Text {
                            anchors.centerIn: parent
                            text: {
                                if (modelData.category === "basic") return "B"
                                if (modelData.category === "composite") return "C"
                                return "S"
                            }
                            color: {
                                if (modelData.category === "basic") return root.accentColor
                                if (modelData.category === "composite") return tokens.pageAccentPrimary
                                return tokens.chartSeries7
                            }
                            font.pixelSize: 12
                            font.bold: true
                            font.family: root.monoFont
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            text: modelData.name
                            color: root.inkColor
                            font.pixelSize: 11
                            font.bold: true
                            font.family: root.bodyFont
                        }

                        Text {
                            text: modelData.label + " — " + modelData.description
                            color: root.mutedInkColor
                            font.pixelSize: 9
                            font.family: root.bodyFont
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        // 端口摘要
                        RowLayout {
                            visible: modelData.eventInputs.length + modelData.eventOutputs.length + modelData.dataInputs.length + modelData.dataOutputs.length > 0
                            spacing: 4

                            Repeater {
                                model: modelData.eventInputs
                                delegate: Rectangle {
                                    required property var modelData
                                    implicitWidth: tagText.implicitWidth + 6
                                    implicitHeight: 14
                                    radius: 3
                                    color: Qt.rgba(0.13, 0.78, 0.59, 0.12)
                                    Text {
                                        id: tagText
                                        anchors.centerIn: parent
                                        text: "▷" + modelData.name
                                        color: root.accentColor
                                        font.pixelSize: 7
                                        font.family: root.monoFont
                                    }
                                }
                            }
                            Repeater {
                                model: modelData.dataInputs
                                delegate: Rectangle {
                                    required property var modelData
                                    implicitWidth: tagText2.implicitWidth + 6
                                    implicitHeight: 14
                                    radius: 3
                                    color: Qt.rgba(0.3, 0.6, 1.0, 0.12)
                                    Text {
                                        id: tagText2
                                        anchors.centerIn: parent
                                        text: modelData.name
                                        color: tokens.pageAccentPrimary
                                        font.pixelSize: 7
                                        font.family: root.monoFont
                                    }
                                }
                            }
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
                        var fbInfo = {
                            name: modelData.name,
                            fbType: modelData.fbType,
                            eventInputs: modelData.eventInputs,
                            eventOutputs: modelData.eventOutputs,
                            dataInputs: modelData.dataInputs,
                            dataOutputs: modelData.dataOutputs
                        }
                        // Emit signal to parent workspace to add FB
                        root.controller.addFunctionBlock(
                            fbInfo.name,
                            fbInfo.fbType,
                            fbInfo.eventInputs,
                            fbInfo.eventOutputs,
                            fbInfo.dataInputs,
                            fbInfo.dataOutputs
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

                Text {
                    anchors.centerIn: parent
                    text: "无匹配功能块"
                    color: root.mutedInkColor
                    font.pixelSize: 11
                    font.family: root.bodyFont
                }
            }
        }
    }
}
