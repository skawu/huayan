pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: card

    // ── Public properties ──
    property string templateTitle: ""
    property string templateDesc: ""
    property string templateCategory: ""
    property color previewColor: HyPrototypeTheme.accent
    property string previewIcon: "◉"

    implicitWidth: 260
    implicitHeight: 280
    radius: HyPrototypeTheme.radiusLg
    color: hoverHandler.hovered ? HyPrototypeTheme.panelAlt : HyPrototypeTheme.panel
    border.width: 1
    border.color: hoverHandler.hovered ? HyPrototypeTheme.highlight : HyPrototypeTheme.border

    scale: hoverHandler.hovered ? 1.03 : 1.0
    Behavior on scale { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
    Behavior on border.color { ColorAnimation { duration: 150 } }
    Behavior on color { ColorAnimation { duration: 150 } }

    HoverHandler { id: hoverHandler }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ── Preview area ──
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 150
            radius: HyPrototypeTheme.radiusLg
            color: Qt.darker(previewColor, 1.5)

            // Bottom corners flat to merge with card body
            Rectangle {
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                height: HyPrototypeTheme.radiusLg
                color: parent.color
            }

            // Placeholder preview icon
            Text {
                anchors.centerIn: parent
                text: previewIcon
                color: previewColor
                font.pixelSize: 48
                font.family: HyPrototypeTheme.bodyFont
                opacity: 0.7
            }

            // Category badge
            Rectangle {
                anchors { top: parent.top; left: parent.left; margins: 8 }
                implicitWidth: catLabel.implicitWidth + 16
                implicitHeight: 22
                radius: 4
                color: "#1a000000"
                border.width: 1
                border.color: Qt.alpha(previewColor, 0.4)

                Text {
                    id: catLabel
                    anchors.centerIn: parent
                    text: card.templateCategory
                    color: previewColor
                    font.pixelSize: 10
                    font.family: HyPrototypeTheme.bodyFont
                }
            }
        }

        // ── Info area ──
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 12
            spacing: 4

            Text {
                Layout.fillWidth: true
                text: card.templateTitle
                color: HyPrototypeTheme.ink
                font.pixelSize: 15
                font.bold: true
                font.family: HyPrototypeTheme.headingFont
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                Layout.fillHeight: true
                text: card.templateDesc
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
                wrapMode: Text.WordWrap
                elide: Text.ElideRight
                maximumLineCount: 2
            }

            Item { Layout.preferredHeight: 4 }

            // ── Install button ──
            Rectangle {
                id: installBtn
                Layout.fillWidth: true
                implicitHeight: 34
                radius: 6
                color: btnHover.hovered ? tokens.colorAccent : HyPrototypeTheme.highlight

                Behavior on color { ColorAnimation { duration: 120 } }

                Text {
                    anchors.centerIn: parent
                    text: "安装"
                    color: "#FFFFFF"
                    font.pixelSize: 13
                    font.bold: true
                    font.family: HyPrototypeTheme.bodyFont
                }

                HoverHandler { id: btnHover }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: card.installClicked()
                }
            }
        }
    }

    // ── Card click → detail ──
    signal cardClicked()
    signal installClicked()

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: card.cardClicked()
        z: -1
    }
}
