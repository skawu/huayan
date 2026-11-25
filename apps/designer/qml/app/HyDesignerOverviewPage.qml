import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents
import "../prototype"
import "../components"
import "../prototype/overview/components"

Item {
    id: root

    readonly property color sidebarBg: HyDesignerPageTheme.panel
    readonly property color sidebarBorder: HyDesignerPageTheme.border
    readonly property color canvasBg: HyDesignerPageTheme.bgDark
    readonly property color ink: HyDesignerPageTheme.ink
    readonly property color muted: HyDesignerPageTheme.muted
    readonly property color accent: HyDesignerPageTheme.accent

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ═══ LEFT: Project Tree (260px) ═══
        Rectangle {
            id: leftPanel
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
                    font.family: HyDesignerPageTheme.bodyFont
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

            HyDesignCanvas {
                anchors.fill: parent
            }
        }

        // ═══ RIGHT: Property Inspector (300px) — wired to prototype/overview ═══
        HyPropertyPanel {
            id: rightPanel
            Layout.preferredWidth: 300
            Layout.minimumWidth: 240
            Layout.fillHeight: true
        }
    }

    // ═══ Bottom: Output Panel ═══
    DesignerComponents.HyBottomPanel {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 156
        bottomPanelVisible: true
        activeBottomPanel: "logs"
        bottomPanelTitle: "日志"
        bottomPanelText: "10:24:01.123  信息  运行  工程 煤矿皮带运输系统 加载成功\n10:24:02.345  信息  仿真  仿真已启动\n10:24:05.678  警告  校验  点位 设备.电流 在 3#皮带机 中未绑定\n10:24:06.789  错误  绑定  绑定表达式错误：设备.带速 对象不存在\n10:24:10.234  信息  发布  发布配置检查完成"
        panelColor: HyDesignerPageTheme.panel
        panelSoftColor: HyDesignerPageTheme.panelAlt
        borderColor: HyDesignerPageTheme.border
        inkColor: HyDesignerPageTheme.ink
        mutedInkColor: HyDesignerPageTheme.muted
        highlightColor: accent
        bodyFontFamily: HyDesignerPageTheme.bodyFont
        onHideRequested: {}
    }


}
