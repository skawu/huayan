pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

import "../../../../common/qml/theme" as SharedTokens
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

    readonly property color stateColor: status === "invalid" ? HyTokens.stateCritical : HyTokens.textPrimary

    color: active ? HyTokens.selectionBackground : (rowHover.hovered ? Qt.lighter(HyTokens.surfacePanel, 1.1) : HyTokens.surfacePanel)
    border.width: 1
    border.color: active ? HyTokens.brandPrimaryHover
        : (status === "invalid" ? HyTokens.stateCritical
        : (rowHover.hovered ? HyTokens.brandPrimaryHover : tokens.colorBorderSoft))
    Behavior on color { ColorAnimation { duration: 100 } }

    HoverHandler { id: rowHover }

    Row {
        anchors.fill: parent
        anchors.leftMargin: HyTokens.spaceMd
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
        property color textColor: HyTokens.textPrimary

        width: cellWidth
        text: ""
        color: HyTokens.selectedForeground(rowItem.active, textColor)
        font.pixelSize: 12
        font.family: mono ? HyTokens.fontCodeFamily : HyTokens.fontFamily
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
