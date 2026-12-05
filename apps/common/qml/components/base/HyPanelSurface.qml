pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    property color panelColor: HyThemeTokens.colorBgBase
    property color lineColor: HyThemeTokens.pageSurfacePanelRaised
    property color titleColor: HyThemeTokens.pageTextPrimary
    property color subtitleColor: HyThemeTokens.pageTextMuted
    property alias contentData: contentHost.data

    radius: 22
    color: panelColor
    border.width: 1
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
                    font.pixelSize: 20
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
