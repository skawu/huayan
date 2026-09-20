pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    property int rowIndex: 0
    property string device: ""
    property string name: ""
    property string desc: ""
    property string type: ""
    property string proto: ""
    property string addr: ""
    property string unit: ""
    property string rw: ""
    property string alarm: ""
    property bool active: false

    Layout.fillWidth: true
    implicitHeight: 34
    color: active ? HyPrototypeTheme.tableRowHover : mouseArea.containsMouse ? HyPrototypeTheme.tableRowHover : "transparent"
    border.width: 1
    border.color: active ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        spacing: 0

        Cell { text: String(root.rowIndex + 1); Layout.preferredWidth: 46 }
        Cell { text: root.device; Layout.preferredWidth: 80; mono: true }
        Cell { text: root.name; Layout.preferredWidth: 100; mono: true }
        Cell { text: root.desc; Layout.fillWidth: true }
        Cell { text: root.type; Layout.preferredWidth: 72; mono: true }
        Cell { text: root.proto; Layout.preferredWidth: 72; mono: true }
        Cell { text: root.addr; Layout.preferredWidth: 80; mono: true }
        Cell { text: root.unit; Layout.preferredWidth: 48 }
        Cell { text: root.rw; Layout.preferredWidth: 52 }
        Cell { text: root.alarm; Layout.preferredWidth: 52 }

        Rectangle {
            Layout.preferredWidth: 72; Layout.fillHeight: true; color: "transparent"
            RowLayout {
                anchors.centerIn: parent; spacing: 8
                Text { text: "编辑"; color: tokens.colorAccent; font.pixelSize: 12 }
                Text { text: "删除"; color: tokens.colorDanger; font.pixelSize: 12 }
            }
        }
    }

    HoverHandler { id: mouseArea }

    component Cell: Text {
        property bool mono: false
        text: ""
        color: HyPrototypeTheme.textPrimary
        font.pixelSize: 12
        font.family: mono ? HyPrototypeTheme.monoFont : HyPrototypeTheme.bodyFont
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
