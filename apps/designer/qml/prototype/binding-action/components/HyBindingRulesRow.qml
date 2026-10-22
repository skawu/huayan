pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import "../.."

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: rowItem
    Layout.fillWidth: true
    implicitHeight: 34

    property string prop: ""
    property string source: ""
    property string rule: ""
    property bool active: false
    // 绑定状态：ok | invalid（#2991 场景复核：Binding 失效必须显式呈现，
    // 错误沿数据质量传播，不以静默回退冒充有效绑定）。
    property string status: "ok"

    readonly property color stateColor: status === "invalid" ? HyPrototypeTheme.dangerRed : HyPrototypeTheme.ink

    color: active ? HyPrototypeTheme.rowActive : (rowHover.hovered ? Qt.lighter(HyPrototypeTheme.rowInactive, 1.1) : HyPrototypeTheme.rowInactive)
    border.width: 1
    border.color: active ? HyPrototypeTheme.highlight
        : (status === "invalid" ? HyPrototypeTheme.dangerRed
        : (rowHover.hovered ? HyPrototypeTheme.highlight : tokens.colorBorderSoft))
    Behavior on color { ColorAnimation { duration: 100 } }

    HoverHandler { id: rowHover }

    Row {
        anchors.fill: parent
        anchors.leftMargin: HyPrototypeTheme.marginPage
        spacing: 10

        Cell { text: rowItem.prop; cellWidth: 78 }
        Cell {
            text: (rowItem.status === "invalid" ? "⚠ " : "") + rowItem.source
            cellWidth: 230
            mono: true
            textColor: rowItem.stateColor
        }
        Cell { text: rowItem.rule; cellWidth: 520; textColor: rowItem.stateColor }
    }

    component Cell: Text {
        property int cellWidth: 100
        property bool mono: false
        property color textColor: HyPrototypeTheme.ink

        width: cellWidth
        text: ""
        color: textColor
        font.pixelSize: 12
        font.family: mono ? HyPrototypeTheme.monoFont : HyPrototypeTheme.bodyFont
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
