pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import "../.."

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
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

    // #1177 G4/P14：作为 ListView delegate，必须显式绑定视图宽度。`Layout.fillWidth`
    // 仅在 Layout 容器内生效，在 ListView 中会被忽略，导致 delegate 宽度塌缩、
    // 行内 RowLayout 被挤压到同一点造成文字叠压。与设备模型表 delegate 保持一致。
    width: ListView.view ? ListView.view.width : implicitWidth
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
