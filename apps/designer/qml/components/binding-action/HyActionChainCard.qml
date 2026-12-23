pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: cardItem
    Layout.fillWidth: true
    Layout.preferredHeight: 106
    radius: HyTokens.radiusMd
    color: HyTokens.surfacePanel
    border.width: 1
    border.color: hoverHandler.hovered ? HyTokens.brandPrimaryHover : HyTokens.borderSubtle

    property string indexText: ""
    property string title: ""
    property string note: ""

    property real normalScale: 1.0
    property real hoverScale: 1.02

    scale: hoverHandler.hovered ? hoverScale : normalScale
    opacity: hoverHandler.hovered ? 1.0 : 0.95
    Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
    Behavior on opacity { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
    Behavior on border.color { ColorAnimation { duration: 120 } }

    HoverHandler { id: hoverHandler }

    Column {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd
        spacing: 5

        Text {
            text: "步骤 " + cardItem.indexText
            color: HyTokens.brandPrimaryHover
            font.pixelSize: 11
            font.family: HyTokens.fontCodeFamily
        }

        Text {
            text: cardItem.title
            color: HyTokens.textPrimary
            font.pixelSize: 15
            font.bold: true
            font.family: HyTokens.fontFamily
        }

        Text {
            text: cardItem.note
            color: HyTokens.textSecondary
            font.pixelSize: 11
            font.family: HyTokens.fontCodeFamily
            elide: Text.ElideRight
            width: parent.width
        }
    }
}
