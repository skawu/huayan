pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: cardItem
    Layout.fillWidth: true
    Layout.preferredHeight: 106
    radius: HyPrototypeTheme.radiusMd
    color: HyPrototypeTheme.rowInactive
    border.width: 1
    border.color: hoverHandler.hovered ? HyPrototypeTheme.highlight : HyPrototypeTheme.border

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
        anchors.margins: HyPrototypeTheme.marginPage
        spacing: 5

        Text {
            text: "步骤 " + cardItem.indexText
            color: HyPrototypeTheme.highlight
            font.pixelSize: 11
            font.family: HyPrototypeTheme.monoFont
        }

        Text {
            text: cardItem.title
            color: HyPrototypeTheme.ink
            font.pixelSize: 15
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        Text {
            text: cardItem.note
            color: HyPrototypeTheme.muted
            font.pixelSize: 11
            font.family: HyPrototypeTheme.monoFont
            elide: Text.ElideRight
            width: parent.width
        }
    }
}
