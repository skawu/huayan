pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    // #1177 新建点位：本组件只发用户意图，工程事实写入由宿主壳执行。
    signal newPointRequested()
    // 真实点位定义数量（由宿主注入），不再显示硬编码示例计数。
    property int pointCount: 0
    id: root
    Layout.fillWidth: true
    implicitHeight: 80
    color: HyPrototypeTheme.bgLight
    border.width: 1
    border.color: HyPrototypeTheme.borderLight

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        // ── Row 1: Title + action buttons ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Label {
                text: "点位定义（" + root.pointCount + "）"
                color: HyPrototypeTheme.textPrimary
                font.pixelSize: 18
                font.bold: true
                font.family: HyPrototypeTheme.headingFont
            }

            Item { Layout.fillWidth: true }

            // "新建点位" button
            Rectangle {
                implicitWidth: 88
                implicitHeight: 32
                radius: 4
                color: hoverArea1.containsMouse ? tokens.pageAccentPrimary : HyPrototypeTheme.primaryBlue

                Text {
                    anchors.centerIn: parent
                    text: "新建点位"
                    color: HyPrototypeTheme.onAccentText
                    font.pixelSize: 13
                    font.family: HyPrototypeTheme.bodyFont
                }

                MouseArea {
                    id: hoverArea1
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.newPointRequested()
                }
            }

            // "从文件导入" button
            Rectangle {
                implicitWidth: 88
                implicitHeight: 32
                radius: 4
                color: hoverArea2.containsMouse ? tokens.pageAccentPrimary : HyPrototypeTheme.primaryBlue

                Text {
                    anchors.centerIn: parent
                    text: "从文件导入"
                    color: HyPrototypeTheme.onAccentText
                    font.pixelSize: 13
                    font.family: HyPrototypeTheme.bodyFont
                }

                MouseArea {
                    id: hoverArea2
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                }
            }

            // "删除所选" button (danger)
            Rectangle {
                implicitWidth: 88
                implicitHeight: 32
                radius: 4
                color: hoverArea3.containsMouse ? tokens.colorDanger : HyPrototypeTheme.dangerRed

                Text {
                    anchors.centerIn: parent
                    text: "删除所选"
                    color: HyPrototypeTheme.onAccentText
                    font.pixelSize: 13
                    font.family: HyPrototypeTheme.bodyFont
                }

                MouseArea {
                    id: hoverArea3
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                }
            }
        }

        // ── Row 2: Filter bar ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Type dropdown
            Rectangle {
                implicitWidth: 140
                implicitHeight: 30
                radius: 4
                color: HyPrototypeTheme.onAccentText
                border.width: 1
                border.color: HyPrototypeTheme.borderLight

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 6

                    Text {
                        text: "点位类型"
                        color: HyPrototypeTheme.textSecondary
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.bodyFont
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: "\u25BC"
                        color: HyPrototypeTheme.textSecondary
                        font.pixelSize: 10
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                }
            }

            // Category dropdown
            Rectangle {
                implicitWidth: 140
                implicitHeight: 30
                radius: 4
                color: HyPrototypeTheme.onAccentText
                border.width: 1
                border.color: HyPrototypeTheme.borderLight

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 6

                    Text {
                        text: "所属分类"
                        color: HyPrototypeTheme.textSecondary
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.bodyFont
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: "\u25BC"
                        color: HyPrototypeTheme.textSecondary
                        font.pixelSize: 10
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                }
            }

            // Search input
            Rectangle {
                implicitWidth: 220
                implicitHeight: 30
                radius: 4
                color: HyPrototypeTheme.onAccentText
                border.width: 1
                border.color: HyPrototypeTheme.borderLight

                Text {
                    anchors {
                        verticalCenter: parent.verticalCenter
                        left: parent.left
                        leftMargin: 10
                    }
                    text: "搜索名称/编号..."
                    color: tokens.colorTextPrimary
                    font.pixelSize: 12
                    font.family: HyPrototypeTheme.bodyFont
                }
            }

            // "查询" button
            Rectangle {
                implicitWidth: 64
                implicitHeight: 30
                radius: 4
                color: queryHover.containsMouse ? tokens.pageAccentPrimary : HyPrototypeTheme.primaryBlue

                Text {
                    anchors.centerIn: parent
                    text: "查询"
                    color: HyPrototypeTheme.onAccentText
                    font.pixelSize: 13
                    font.family: HyPrototypeTheme.bodyFont
                }

                MouseArea {
                    id: queryHover
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                }
            }
        }
    }
}
