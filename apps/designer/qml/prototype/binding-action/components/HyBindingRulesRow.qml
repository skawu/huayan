pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: rowItem
    Layout.fillWidth: true
    implicitHeight: 34

    property string prop: ""
    property string source: ""
    property string rule: ""
    property bool active: false

    color: active ? HyPrototypeTheme.rowActive : (rowHover.hovered ? Qt.lighter(HyPrototypeTheme.rowInactive, 1.1) : HyPrototypeTheme.rowInactive)
    border.width: 1
    border.color: active ? HyPrototypeTheme.highlight : (rowHover.hovered ? HyPrototypeTheme.highlight : tokens.colorBorderSoft)
    Behavior on color { ColorAnimation { duration: 100 } }

    HoverHandler { id: rowHover }

    Row {
        anchors.fill: parent
        anchors.leftMargin: HyPrototypeTheme.marginPage
        spacing: 10

        Cell { text: rowItem.prop; cellWidth: 78 }
        Cell { text: rowItem.source; cellWidth: 230; mono: true }
        Cell { text: rowItem.rule; cellWidth: 520 }
    }

    component Cell: Text {
        property int cellWidth: 100
        property bool mono: false

        width: cellWidth
        text: ""
        color: HyPrototypeTheme.ink
        font.pixelSize: 12
        font.family: mono ? HyPrototypeTheme.monoFont : HyPrototypeTheme.bodyFont
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
