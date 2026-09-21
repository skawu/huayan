import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents
import "../prototype"

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    readonly property color sidebarBg: HyPrototypeTheme.panel
    readonly property color sidebarBorder: HyPrototypeTheme.border
    readonly property color canvasBg: HyPrototypeTheme.bgDark
    readonly property color ink: HyPrototypeTheme.ink
    readonly property color muted: HyPrototypeTheme.muted
    readonly property color accent: HyPrototypeTheme.accent

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ═══ LEFT: Project Tree (260px) ═══
        Rectangle {
            Layout.preferredWidth: 260
            Layout.minimumWidth: 200
            Layout.fillHeight: true
            color: sidebarBg

            Rectangle {
                anchors { top: parent.top; right: parent.right; bottom: parent.bottom }
                width: 1; color: sidebarBorder
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 0

                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 8; Layout.topMargin: 4
                    text: "工程模型"
                    color: ink
                    font.pixelSize: 14; font.bold: true
                    font.family: HyPrototypeTheme.bodyFont
                }

                Item { Layout.preferredHeight: 8 }

                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    ScrollBar.vertical.policy: ScrollBar.AsNeeded

                    ColumnLayout {
                        width: leftPanel.width - 16
                        spacing: 2

                        HyTreeNode {
                            node: ({
                                title: "煤矿皮带运输系统",
                                expanded: true,
                                children: [
                                    { title: "设备模型", expanded: true, children: [
                                        { title: "皮带机", leaf: true },
                                        { title: "转载机", leaf: true },
                                        { title: "破碎机", leaf: true },
                                        { title: "水泵", leaf: true },
                                        { title: "摄像头", leaf: true },
                                        { title: "电机", leaf: true },
                                        { title: "风机", leaf: true }
                                    ]},
                                    { title: "设备实例", expanded: true, children: [
                                        { title: "主井皮带系统", leaf: true },
                                        { title: "1#皮带机", leaf: true },
                                        { title: "2#皮带机", leaf: true },
                                        { title: "3#皮带机", leaf: true },
                                        { title: "转载机1", leaf: true },
                                        { title: "转载机2", leaf: true },
                                        { title: "水泵房", leaf: true },
                                        { title: "水泵1", leaf: true },
                                        { title: "水泵2", leaf: true }
                                    ]},
                                    { title: "点位", expanded: false, children: [] },
                                    { title: "画面", expanded: true, children: [
                                        { title: "总览画面", leaf: true, active: true },
                                        { title: "皮带机画面", leaf: true },
                                        { title: "水泵房画面", leaf: true },
                                        { title: "报警画面", leaf: true }
                                    ]},
                                    { title: "报警", expanded: false, children: [] },
                                    { title: "趋势", expanded: false, children: [] },
                                    { title: "通信", expanded: false, children: [] },
                                    { title: "权限", expanded: false, children: [] }
                                ]
                            })
                        }
                    }
                }
            }
        }

        // ═══ CENTER: Overview Scene ═══
        Rectangle {
            id: centerCanvas
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: canvasBg
            clip: true

            DesignerComponents.DesignerOverviewScene {
                id: scene
                anchors.centerIn: parent
                width: 1920
                height: 1080
                scale: Math.min(parent.width / 1920, parent.height / 1080)
                inkColor: root.ink
                mutedInkColor: root.muted
                panelColor: HyPrototypeTheme.panel
                panelAltColor: HyPrototypeTheme.panelAlt
                panelSoftColor: HyPrototypeTheme.panelSoft
                borderColor: HyPrototypeTheme.border
                accentColor: HyPrototypeTheme.accent
                highlightColor: HyPrototypeTheme.highlight
                headingFontFamily: HyPrototypeTheme.headingFont
                bodyFontFamily: HyPrototypeTheme.bodyFont
                monoFontFamily: HyPrototypeTheme.monoFont
            }
        }

        // ═══ RIGHT: Property Inspector (300px) ═══
        Rectangle {
            id: rightPanel
            Layout.preferredWidth: 300
            Layout.minimumWidth: 240
            Layout.fillHeight: true
            color: sidebarBg

            Rectangle {
                anchors { top: parent.top; left: parent.left; bottom: parent.bottom }
                width: 1; color: sidebarBorder
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Tab bar
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 36
                    color: tokens.pageSurfaceRaised
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        spacing: 0
                        Repeater {
                            model: ["属性", "事件", "样式", "数据绑定"]
                            delegate: Rectangle {
                                property int idx: model.index
                                property string label: model.modelData
                                Layout.preferredWidth: 64
                                Layout.fillHeight: true
                                color: idx === 0 ? sidebarBg : "transparent"
                                Label {
                                    anchors.centerIn: parent
                                    text: label
                                    color: idx === 0 ? ink : muted
                                    font.pixelSize: 12
                                    font.family: HyPrototypeTheme.bodyFont
                                }
                                Rectangle {
                                    anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
                                    width: 32; height: 2
                                    color: idx === 0 ? accent : "transparent"
                                }
                            }
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    ScrollBar.vertical.policy: ScrollBar.AsNeeded

                    ColumnLayout {
                        width: rightPanel.width - 16
                        spacing: 0

                        // Section header as inline item
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 28
                            color: "transparent"
                            Label {
                                anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
                                text: "基本"
                                color: muted; font.pixelSize: 11; font.bold: true
                            }
                            Rectangle {
                                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 12; rightMargin: 12 }
                                height: 1; color: tokens.colorBorder
                            }
                        }
                        PropRow { lbl: "对象名称"; val: "Conveyor_1" }
                        PropRow { lbl: "显示名称"; val: "1#皮带机" }
                        PropRow { lbl: "对象类型"; val: "皮带机" }
                        PropRow { lbl: "可见"; val: "true"; valColor: accent }

                        Item { Layout.preferredHeight: 8 }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 28; color: "transparent"
                            Label {
                                anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
                                text: "位置与大小"; color: muted; font.pixelSize: 11; font.bold: true
                            }
                            Rectangle {
                                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 12; rightMargin: 12 }
                                height: 1; color: tokens.colorBorder
                            }
                        }
                        PropRow { lbl: "X"; val: "320"; showSteppers: true }
                        PropRow { lbl: "Y"; val: "120"; showSteppers: true }
                        PropRow { lbl: "宽度"; val: "520"; showSteppers: true }
                        PropRow { lbl: "高度"; val: "120"; showSteppers: true }
                        PropRow { lbl: "旋转"; val: "0°"; showRotation: true }

                        Item { Layout.preferredHeight: 8 }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 28; color: "transparent"
                            Label {
                                anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
                                text: "外观"; color: muted; font.pixelSize: 11; font.bold: true
                            }
                            Rectangle {
                                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 12; rightMargin: 12 }
                                height: 1; color: tokens.colorBorder
                            }
                        }
                        PropRow { lbl: "边框颜色"; val: tokens.pageAccentPrimary; showColor: true; colorValue: tokens.pageAccentPrimary }
                        PropRow { lbl: "背景颜色"; val: tokens.pageSurfaceRaised; showColor: true; colorValue: tokens.pageSurfaceRaised }
                        PropRow { lbl: "边框半径"; val: "4"; showSteppers: true }
                        PropRow { lbl: "不透明度"; val: "100%"; showSteppers: true }

                        Item { Layout.preferredHeight: 8 }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 28; color: "transparent"
                            Label {
                                anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
                                text: "数据绑定"; color: muted; font.pixelSize: 11; font.bold: true
                            }
                            Rectangle {
                                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 12; rightMargin: 12 }
                                height: 1; color: tokens.colorBorder
                            }
                        }

                        // Data binding rows
                        BindingRow { text: "运行状态 → 设备.运行状态"; active: true }
                        BindingRow { text: "带速 → 设备.带速"; active: false }
                        BindingRow { text: "电流 → 设备.电流"; active: false }

                        Item { Layout.preferredHeight: 8 }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 28; color: "transparent"
                            Label {
                                anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
                                text: "动作"; color: muted; font.pixelSize: 11; font.bold: true
                            }
                            Rectangle {
                                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 12; rightMargin: 12 }
                                height: 1; color: tokens.colorBorder
                            }
                        }
                        PropRow { lbl: "动作"; val: "无"; showDropdown: true }
                        PropRow { lbl: "单步动作"; val: "打开画面"; showDropdown: true }
                        PropRow { lbl: "双击动作"; val: "无"; showDropdown: true }
                    }
                }
            }
        }
    }

    // ═══ Bottom: Output Panel ═══
    DesignerComponents.DesignerBottomPanel {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 156
        bottomPanelVisible: true
        activeBottomPanel: "logs"
        bottomPanelTitle: "日志"
        bottomPanelText: "10:24:01.123  信息  运行  工程 煤矿皮带运输系统 加载成功\n10:24:02.345  信息  仿真  仿真已启动\n10:24:05.678  警告  校验  点位 设备.电流 在 3#皮带机 中未绑定\n10:24:06.789  错误  绑定  绑定表达式错误：设备.带速 对象不存在\n10:24:10.234  信息  发布  发布配置检查完成"
        panelColor: HyPrototypeTheme.panel
        panelSoftColor: HyPrototypeTheme.panelAlt
        borderColor: HyPrototypeTheme.border
        inkColor: HyPrototypeTheme.ink
        mutedInkColor: HyPrototypeTheme.muted
        highlightColor: accent
        bodyFontFamily: HyPrototypeTheme.bodyFont
        onHideRequested: {}
    }

    // ═══ Inline: Property Row ═══
    component PropRow: Rectangle {
        property string lbl: ""
        property string val: ""
        property color valColor: root.ink
        property bool showColor: false
        property string colorValue: ""
        property bool showSteppers: false
        property bool showRotation: false
        property bool showDropdown: false

        Layout.fillWidth: true
        implicitHeight: 28
        color: "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16; anchors.rightMargin: 12
            spacing: 8

            Label {
                text: lbl; color: root.muted; font.pixelSize: 11
                font.family: HyPrototypeTheme.bodyFont
                Layout.preferredWidth: 64
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 22; radius: 3
                color: tokens.colorBgBase
                border { width: 1; color: tokens.colorBorder }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 6; anchors.rightMargin: showSteppers || showRotation || showDropdown ? 2 : 6
                    spacing: 6

                    Rectangle {
                        visible: showColor
                        Layout.alignment: Qt.AlignVCenter
                        Layout.preferredWidth: 14; Layout.preferredHeight: 14; radius: 3
                        color: colorValue
                        border.width: 1; border.color: tokens.pageTextDim
                    }

                    Label {
                        Layout.fillWidth: true
                        text: val; color: valColor; font.pixelSize: 11
                        font.family: HyPrototypeTheme.monoFont
                        verticalAlignment: Text.AlignVCenter
                    }

                    // Stepper buttons for numeric fields
                    Row {
                        visible: showSteppers
                        Layout.alignment: Qt.AlignVCenter
                        spacing: 0
                        Rectangle {
                            width: 16; height: 16; radius: 2
                            color: tokens.colorBorderSoft
                            Text { anchors.centerIn: parent; text: "−"; color: root.muted; font.pixelSize: 10 }
                        }
                        Rectangle {
                            width: 16; height: 16; radius: 2
                            color: tokens.colorBorderSoft
                            Text { anchors.centerIn: parent; text: "+"; color: root.muted; font.pixelSize: 10 }
                        }
                    }

                    // Rotation arrows
                    Row {
                        visible: showRotation
                        Layout.alignment: Qt.AlignVCenter
                        spacing: 2
                        Text { text: "↺"; color: root.muted; font.pixelSize: 12 }
                        Text { text: "↻"; color: root.muted; font.pixelSize: 12 }
                    }

                    // Dropdown arrow
                    Text {
                        visible: showDropdown
                        Layout.alignment: Qt.AlignVCenter
                        text: "▼"; color: root.muted; font.pixelSize: 9
                    }
                }
            }
        }
    }

    // ═══ Inline: Data Binding Row ═══
    component BindingRow: Rectangle {
        property string text: ""
        property bool active: false

        Layout.fillWidth: true
        Layout.leftMargin: 12; Layout.rightMargin: 12
        Layout.topMargin: 4
        implicitHeight: 24; radius: 4; color: tokens.colorBgBase

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8; anchors.rightMargin: 6
            spacing: 4

            Label {
                Layout.fillWidth: true
                text: parent.parent.text
                color: active ? accent : muted
                font.pixelSize: 11
                font.family: HyPrototypeTheme.monoFont
            }

            Text {
                text: "▼"; color: muted; font.pixelSize: 9
            }
        }
    }
}
