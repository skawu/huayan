pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root

    // ── Public properties ──
    property string deviceName: ""
    property string brand: ""
    property string protocol: ""
    property string iconText: "●"
    property color iconColor: HyTokens.brandPrimary
    property int viewMode: 0  // 0 = grid, 1 = list

    implicitWidth: 160
    implicitHeight: 150
    radius: HyTokens.radiusMd
    color: HyTokens.surfacePanelSoft
    border.width: 1
    border.color: hoverHandler.hovered
        ? HyTokens.brandPrimaryHover
        : Qt.rgba(35/255, 66/255, 95/255, 0.5)

    // ── Hover glow outline ──
    Rectangle {
        anchors.fill: parent
        anchors.margins: hoverHandler.hovered ? 1 : 0
        radius: root.radius
        color: "transparent"
        border.width: hoverHandler.hovered ? 1 : 0
        border.color: Qt.rgba(78/255, 178/255, 255/255, 0.25)
    }

    // ── Hover elevation shift ──
    transform: [
        Translate {
            y: hoverHandler.hovered ? -2 : 0
        }
    ]

    Behavior on border.color { ColorAnimation { duration: 180 } }
    Behavior on transform { enabled: true }

    HoverHandler {
        id: hoverHandler
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 6

        // ── Icon area ──
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 48
            Layout.preferredHeight: 48
            radius: HyTokens.radiusSm
            color: Qt.rgba(32/255, 201/255, 151/255, 0.1)
            border.width: 1
            border.color: Qt.rgba(32/255, 201/255, 151/255, 0.3)

            Text {
                anchors.centerIn: parent
                text: root.iconText
                color: root.iconColor
                font.pixelSize: 22
                font.family: HyTokens.fontCodeFamily
            }
        }

        // ── Device name ──
        Text {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignHCenter
            text: root.deviceName
            color: HyTokens.textPrimary
            font.pixelSize: 12
            font.bold: true
            font.family: HyTokens.fontFamily
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            maximumLineCount: 2
            wrapMode: Text.WordWrap
        }

        Item { Layout.fillHeight: true }

        // ── Badges row ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            // Brand badge
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: brandLabel.implicitWidth + 10
                implicitHeight: 18
                radius: 3
                color: Qt.rgba(78/255, 178/255, 255/255, 0.12)
                Text {
                    id: brandLabel
                    anchors.centerIn: parent
                    text: root.brand
                    color: HyTokens.brandPrimaryHover
                    font.pixelSize: 10
                    font.family: HyTokens.fontFamily
                }
            }

            // Protocol badge
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: protoLabel.implicitWidth + 10
                implicitHeight: 18
                radius: 3
                color: Qt.rgba(32/255, 201/255, 151/255, 0.12)
                Text {
                    id: protoLabel
                    anchors.centerIn: parent
                    text: root.protocol
                    color: HyTokens.brandPrimary
                    font.pixelSize: 10
                    font.family: HyTokens.fontFamily
                }
            }
        }
    }

    // ── Click handler ──
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
    }
}
