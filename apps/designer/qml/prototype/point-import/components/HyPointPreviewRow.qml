pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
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

    Row {
        anchors.fill: parent
        anchors.leftMargin: 8

        Cell { text: String(root.rowIndex + 1); w: 60 }
        Cell { text: root.name; w: 140; mono: true }
        Cell { text: root.type; w: 120; mono: true }
        Cell { text: root.proto; w: 140 }

        Rectangle {
            width: 120; height: parent.height; color: "transparent"
            RowLayout {
                anchors.centerIn: parent; spacing: 8
                Text { text: "编辑"; color: "#1890FF"; font.pixelSize: 12 }
                Text { text: "删除"; color: "#FF4D4F"; font.pixelSize: 12 }
            }
        }
    }

    HoverHandler { id: mouseArea }

    component Cell: Text {
        property int w: 80
        property bool mono: false
        width: w
        text: ""
        color: HyPrototypeTheme.textPrimary
        font.pixelSize: 12
        font.family: mono ? HyPrototypeTheme.monoFont : HyPrototypeTheme.bodyFont
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
