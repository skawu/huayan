pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    property color panelColor: tokens.colorBgBase
    property color panelAltColor: tokens.shadowColorBase
    property color accentColor: tokens.pageAccentPrimary
    property color titleColor: tokens.pageSuccess
    property color borderColor: tokens.pageSurfacePanelRaised
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextMuted
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"

    signal newProjectRequested()
    signal openProjectRequested()
    signal openSampleRequested()
    signal openRecentRequested(string filePath)
    signal runProjectRequested()

    color: Qt.darker(panelColor, 1.08)

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 48
        spacing: 32

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8

            Text {
                text: "Huayan Designer"
                color: titleColor
                font.pixelSize: 42
                font.bold: true
                font.family: headingFontFamily
                font.letterSpacing: 2
            }

            Text {
                // #2727：版本来自唯一构建期权威，禁止硬编码。
                text: "V" + huayanProductVersion
                color: mutedInkColor
                font.pixelSize: 16
                font.family: bodyFontFamily
            }
        }

        Item { Layout.fillHeight: true }

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 12
            Layout.preferredWidth: 320

            component WelcomeButton: Rectangle {
                id: btn
                required property string label
                // 悬停反馈：本内联组件的根是 `Rectangle`（**没有** `hovered` 属性），原写法
                // `btn.hovered` 恒为 undefined ⇒ 悬停配色静默失效（qmllint `missing-property` 命中）。
                // 改用 `HoverHandler`（Qt 6 推荐、被动不抢事件）作为唯一悬停源。
                HoverHandler { id: btnHover }
                property string iconName: ""
                implicitWidth: 320
                implicitHeight: 52
                radius: 12
                color: btnHover.hovered ? Qt.lighter(panelAltColor, 1.08) : panelAltColor
                border.width: 1
                border.color: btnHover.hovered ? accentColor : borderColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12

                    Rectangle {
                        implicitWidth: 28
                        implicitHeight: 28
                        radius: 14
                        color: btnHover.hovered ? Qt.lighter(accentColor, 1.2) : accentColor
                        opacity: btnHover.hovered ? 0.25 : 0.18
                    }

                    Text {
                        text: btn.label
                        color: inkColor
                        font.pixelSize: 15
                        font.family: bodyFontFamily
                        font.bold: true
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignLeft
                    }

                    Text {
                        text: "→"
                        color: btnHover.hovered ? accentColor : mutedInkColor
                        font.pixelSize: 16
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        if (btn.label === "新建工程") root.newProjectRequested()
                        else if (btn.label === "打开工程") root.openProjectRequested()
                        else if (btn.label === "打开样例") root.openSampleRequested()
                        else if (btn.label === "运行当前工程") root.runProjectRequested()
                    }
                }
            }

            WelcomeButton { label: "新建工程"; iconName: "new" }
            WelcomeButton { label: "打开工程"; iconName: "open" }
            WelcomeButton { label: "打开样例"; iconName: "sample" }

            Rectangle {
                implicitHeight: 1
                Layout.fillWidth: true
                color: borderColor
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    text: "最近工程"
                    color: mutedInkColor
                    font.pixelSize: 12
                    font.family: bodyFontFamily
                }

                Repeater {
                    model: [
                        { name: "huayan-v1-baseline.hy", path: "examples/projects/v1/" },
                        { name: "conveyor-line-monitoring.hy", path: "examples/projects/v1/scenarios/" },
                        { name: "power-environment-monitoring.hy", path: "examples/projects/v1/scenarios/" }
                    ]

                    delegate: Rectangle {
                        required property string name
                        required property string path
                        Layout.fillWidth: true
                        implicitHeight: 40
                        radius: 8
                        color: "transparent"
                        border.width: 0

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8

                            Rectangle {
                                implicitWidth: 4
                                implicitHeight: 4
                                radius: 2
                                color: accentColor
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    text: name
                                    color: inkColor
                                    font.pixelSize: 13
                                    font.family: bodyFontFamily
                                }

                                Text {
                                    text: path
                                    color: mutedInkColor
                                    font.pixelSize: 11
                                    font.family: bodyFontFamily
                                }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            onEntered: parent.color = panelAltColor
                            onExited: parent.color = "transparent"
                            onClicked: root.openRecentRequested(path + name)
                        }
                    }
                }

                Rectangle {
                    implicitHeight: 1
                    Layout.fillWidth: true
                    color: borderColor
                }

                WelcomeButton { label: "运行当前工程"; iconName: "run" }
            }
        }

        Item { Layout.fillHeight: true }

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 4

            Text {
                text: "开源透明 · 本地优先 · 跨平台"
                color: mutedInkColor
                font.pixelSize: 11
                font.family: bodyFontFamily
            }
        }
    }
}
