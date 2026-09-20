pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import "../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens
    id: root

    property color panelColor: tokens.pageSurfaceDeep
    property color panelAltColor: tokens.colorBgBase
    property color accentColor: tokens.pageAccentCyan
    property color borderColor: tokens.pageSurfacePanelRaised
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextMuted
    property string headingFontFamily: "Bahnschrift"
    property string bodyFontFamily: "Segoe UI"

    signal openProjectRequested()
    signal openSampleRequested()
    signal openRecentRequested(string filePath)
    signal viewLogsRequested()
    signal exitRequested()

    color: panelColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 48
        spacing: 32

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8

            Text {
                text: "Huayan Runtime"
                color: accentColor
                font.pixelSize: 36
                font.bold: true
                font.family: headingFontFamily
                font.letterSpacing: 2
            }

            Text {
                // #2727：版本来自唯一构建期权威，禁止硬编码。
                text: "V" + huayanProductVersion
                color: mutedInkColor
                font.pixelSize: 14
                font.family: bodyFontFamily
            }
        }

        Item { Layout.fillHeight: true }

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 12
            Layout.preferredWidth: 320

            component RuntimeButton: Rectangle {
                id: btn
                required property string label
                // 悬停反馈：根是 `Rectangle`（无 `hovered`），原 `btn.hovered` 恒为 undefined
                // ⇒ 悬停边框色静默失效（qmllint `missing-property`）。改用 `HoverHandler`。
                HoverHandler { id: btnHover }
                implicitWidth: 320
                implicitHeight: 48
                radius: 10
                color: panelAltColor
                border.width: 1
                border.color: btnHover.hovered ? accentColor : borderColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 12

                    Text {
                        text: btn.label
                        color: inkColor
                        font.pixelSize: 14
                        font.family: bodyFontFamily
                        font.bold: true
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignLeft
                    }

                    Text {
                        text: "→"
                        color: mutedInkColor
                        font.pixelSize: 14
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        if (btn.label === "打开工程") root.openProjectRequested()
                        else if (btn.label === "打开样例") root.openSampleRequested()
                        else if (btn.label === "查看日志") root.viewLogsRequested()
                        else if (btn.label === "退出") root.exitRequested()
                    }
                }
            }

            RuntimeButton { label: "打开工程" }
            RuntimeButton { label: "打开样例" }

            Rectangle {
                implicitHeight: 1
                Layout.fillWidth: true
                color: borderColor
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: "最近工程"
                    color: mutedInkColor
                    font.pixelSize: 11
                    font.family: bodyFontFamily
                    Layout.alignment: Qt.AlignLeft
                }

                Repeater {
                    model: [
                        { name: "huayan-v1-baseline.hy", path: "examples/projects/v1/" },
                        { name: "conveyor-line-monitoring.hy", path: "examples/projects/v1/scenarios/" },
                        { name: "power-environment-monitoring.hy", path: "examples/projects/v1/scenarios/" }
                    ]

                    delegate: Item {
                        id: delegateItem
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 36

                        Rectangle {
                            anchors.fill: parent
                            radius: 6
                            color: "transparent"

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 8

                                Rectangle {
                                    implicitWidth: 3
                                    implicitHeight: 3
                                    radius: 1.5
                                    color: accentColor
                                }

                                Text {
                                    text: delegateItem.modelData ? delegateItem.modelData.name : ""
                                    color: inkColor
                                    font.pixelSize: 12
                                    font.family: bodyFontFamily
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignLeft
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                hoverEnabled: true
                                onEntered: parent.color = panelAltColor
                                onExited: parent.color = "transparent"
                                onClicked: {
                                    if (delegateItem.modelData) {
                                        root.openRecentRequested(delegateItem.modelData.path + delegateItem.modelData.name)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                implicitHeight: 1
                Layout.fillWidth: true
                color: borderColor
            }

            RuntimeButton { label: "查看日志" }
            RuntimeButton { label: "退出" }
        }

        Item { Layout.fillHeight: true }

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 4

            Text {
                text: "运行时引擎已就绪"
                color: mutedInkColor
                font.pixelSize: 11
                font.family: bodyFontFamily
            }
        }
    }
}
