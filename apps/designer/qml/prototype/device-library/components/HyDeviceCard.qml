pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root

    // ── Public properties ──
    property string deviceName: ""
    property string brand: ""
    property string protocol: ""
    property string iconText: "●"
    property color iconColor: HyPrototypeTheme.accent
    property int viewMode: 0  // 0 = grid, 1 = list

    implicitWidth: 160
    implicitHeight: 150
    radius: HyPrototypeTheme.radiusMd
    color: HyPrototypeTheme.panelSoft
    border.width: 1
    border.color: hoverHandler.hovered
        ? HyPrototypeTheme.highlight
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
            radius: HyPrototypeTheme.radiusSm
            color: Qt.rgba(32/255, 201/255, 151/255, 0.1)
            border.width: 1
            border.color: Qt.rgba(32/255, 201/255, 151/255, 0.3)

            Text {
                anchors.centerIn: parent
                text: root.iconText
                color: root.iconColor
                font.pixelSize: 22
                font.family: HyPrototypeTheme.monoFont
            }
        }

        // ── Device name ──
        Text {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignHCenter
            text: root.deviceName
            color: HyPrototypeTheme.ink
            font.pixelSize: 12
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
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
                    color: HyPrototypeTheme.highlight
                    font.pixelSize: 10
                    font.family: HyPrototypeTheme.bodyFont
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
                    color: HyPrototypeTheme.accent
                    font.pixelSize: 10
                    font.family: HyPrototypeTheme.bodyFont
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
