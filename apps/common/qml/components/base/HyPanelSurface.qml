pragma ComponentBehavior: Bound

import QtQuick
import "../../../qml/theme" as SharedTokens

Rectangle {
    id: root

    property var tokens: SharedTokens.HySharedDesignTokens {}
    property string title: ""
    property string subtitle: ""
    property color panelColor: tokens.colorBgPanel
    property color lineColor: tokens.colorBorder
    property color titleColor: tokens.colorTextPrimary
    property color subtitleColor: tokens.colorTextSecondary
    property alias contentData: contentHost.data

    radius: 22
    color: panelColor
    border.width: tokens.borderThin
    border.color: lineColor

    Column {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14

        Item {
            visible: root.title.length > 0 || root.subtitle.length > 0
            width: parent.width
            height: visible ? implicitHeight : 0
            implicitHeight: titleBlock.implicitHeight

            Column {
                id: titleBlock
                width: parent.width
                spacing: root.subtitle.length > 0 ? 4 : 0

                Text {
                    visible: root.title.length > 0
                    text: root.title
                    color: root.titleColor
                    font.pixelSize: tokens.fontXl
                    font.bold: true
                }

                Text {
                    visible: root.subtitle.length > 0
                    text: root.subtitle
                    color: root.subtitleColor
                    font.pixelSize: 12
                }
            }
        }

        Column {
            id: contentHost
            width: parent.width
            spacing: 12
        }
    }
}
