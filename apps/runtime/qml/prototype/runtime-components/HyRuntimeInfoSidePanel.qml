pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../../designer/qml/prototype"
import "../../alarm"
import "../../components/common"

import "../../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens
    id: root
    Layout.preferredWidth: 340
    Layout.fillHeight: true
    color: HyPrototypeTheme.bgNav
    border.width: 1
    border.color: HyPrototypeTheme.border

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ── Tab Bar ───────────────────────────────────────────
        TabBar {
            id: tabBar
            Layout.fillWidth: true
            Layout.topMargin: HyPrototypeTheme.marginPage
            Layout.leftMargin: HyPrototypeTheme.marginPage
            Layout.rightMargin: HyPrototypeTheme.marginPage
            spacing: 0
            background: Rectangle {
                color: HyPrototypeTheme.bgDarker
                radius: HyPrototypeTheme.radiusSm
            }

            TabButton {
                id: alarmTab
                text: "报警列表"
                font.family: HyPrototypeTheme.headingFont
                font.pixelSize: 13
                implicitWidth: (tabBar.width - tabBar.leftPadding - tabBar.rightPadding) / 3
                implicitHeight: 36
                contentItem: Text {
                    text: alarmTab.text
                    font: alarmTab.font
                    color: alarmTab.checked ? HyPrototypeTheme.highlight : HyPrototypeTheme.muted
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: alarmTab.checked ? HyPrototypeTheme.panel : "transparent"
                    radius: HyPrototypeTheme.radiusSm
                    Rectangle {
                        height: 2
                        width: parent.width - 8
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        color: alarmTab.checked ? HyPrototypeTheme.highlight : "transparent"
                        radius: 1
                    }
                }
            }

            TabButton {
                id: propTab
                text: "属性详情"
                font.family: HyPrototypeTheme.headingFont
                font.pixelSize: 13
                implicitWidth: (tabBar.width - tabBar.leftPadding - tabBar.rightPadding) / 3
                implicitHeight: 36
                contentItem: Text {
                    text: propTab.text
                    font: propTab.font
                    color: propTab.checked ? HyPrototypeTheme.highlight : HyPrototypeTheme.muted
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: propTab.checked ? HyPrototypeTheme.panel : "transparent"
                    radius: HyPrototypeTheme.radiusSm
                    Rectangle {
                        height: 2
                        width: parent.width - 8
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        color: propTab.checked ? HyPrototypeTheme.highlight : "transparent"
                        radius: 1
                    }
                }
            }

            TabButton {
                id: trendTab
                text: "趋势图"
                font.family: HyPrototypeTheme.headingFont
                font.pixelSize: 13
                implicitWidth: (tabBar.width - tabBar.leftPadding - tabBar.rightPadding) / 3
                implicitHeight: 36
                contentItem: Text {
                    text: trendTab.text
                    font: trendTab.font
                    color: trendTab.checked ? HyPrototypeTheme.highlight : HyPrototypeTheme.muted
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: trendTab.checked ? HyPrototypeTheme.panel : "transparent"
                    radius: HyPrototypeTheme.radiusSm
                    Rectangle {
                        height: 2
                        width: parent.width - 8
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        color: trendTab.checked ? HyPrototypeTheme.highlight : "transparent"
                        radius: 1
                    }
                }
            }
        }

        // ── Content Area (StackLayout) ────────────────────────
        StackLayout {
            id: stackLayout
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: HyPrototypeTheme.marginPage
            currentIndex: tabBar.currentIndex

            // ── Tab 0: Alarm List ─────────────────────────────
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                HyAlarmListPanel {
                    anchors.fill: parent
                    title: "当前报警"
                    alarmService: null  // 占位，等待 P2 接入真实告警服务
                }
            }

            // ── Tab 1: Property Detail ────────────────────────
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: HyPrototypeTheme.spacingSm

                    InfoPanel {
                        title: "设备详情"
                        body: "当前设备：1#皮带机\n状态：运行\n带速：2.35 m/s\n电流：56.3 A\n控制权限：允许"
                        h: 150
                    }

                    VideoPanel {}

                    Item { Layout.fillHeight: true }
                }
            }

            // ── Tab 2: Trend Chart ────────────────────────────
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                HyIndustrialTrendPanel {
                    anchors.fill: parent
                    title: "实时趋势"
                    summaryValue: "2.35"
                    summaryLabel: "带速 (m/s)"
                }
            }
        }
    }

    // ── Inline Components（保留原有逻辑）──────────────────────

    component InfoPanel: Rectangle {
        property string title: ""
        property string body: ""
        property int h: 120
        Layout.fillWidth: true
        Layout.preferredHeight: h
        radius: HyPrototypeTheme.radiusMd
        color: HyPrototypeTheme.panel
        border.width: 1
        border.color: HyPrototypeTheme.border
        Text {
            x: 12; y: 10
            text: parent.title
            color: HyPrototypeTheme.ink
            font.pixelSize: 15
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }
        Text {
            x: 12; y: 38
            width: parent.width - 24
            text: parent.body
            color: HyPrototypeTheme.muted
            font.pixelSize: 12
            font.family: HyPrototypeTheme.bodyFont
            wrapMode: Text.WordWrap
            lineHeight: 1.15
        }
    }

    component VideoPanel: Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 160
        radius: HyPrototypeTheme.radiusMd
        color: HyPrototypeTheme.panel
        border.width: 1
        border.color: HyPrototypeTheme.border
        Text {
            x: 12; y: 10
            text: "联动视频"
            color: HyPrototypeTheme.ink
            font.pixelSize: 15
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }
        Rectangle {
            x: 16; y: 42
            width: parent.width - 32
            height: 94
            radius: HyPrototypeTheme.radiusSm
            color: HyPrototypeTheme.bgDarker
            border.width: 1
            border.color: tokens.pageSurfacePanel
            Text {
                anchors.centerIn: parent
                text: "Camera101  1#皮带机头"
                color: HyPrototypeTheme.highlight
                font.pixelSize: 13
                font.family: HyPrototypeTheme.monoFont
            }
        }
    }
}
