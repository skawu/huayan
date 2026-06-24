pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root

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
    color: active ? HyPrototypeTheme.rowActive : mouseArea.containsMouse ? Qt.lighter(HyPrototypeTheme.rowInactive, 1.15) : HyPrototypeTheme.rowInactive
    border.width: 1
    border.color: active ? HyPrototypeTheme.highlight : HyPrototypeTheme.border

    Row {
        anchors.fill: parent
        anchors.leftMargin: 8

        Cell { text: root.device; w: 88 }
        Cell { text: root.name; w: 110; mono: true }
        Cell { text: root.desc; w: 160 }
        Cell { text: root.type; w: 78; mono: true }
        Cell { text: root.proto; w: 82 }
        Cell { text: root.addr; w: 120; mono: true }
        Cell { text: root.unit; w: 60 }
        Cell { text: root.rw; w: 52; mono: true }
        Cell { text: root.alarm; w: 80 }
    }

    HoverHandler { id: mouseArea }

    component Cell: Text {
        property int w: 80
        property bool mono: false
        width: w
        text: ""
        color: HyPrototypeTheme.ink
        font.pixelSize: 12
        font.family: mono ? HyPrototypeTheme.monoFont : HyPrototypeTheme.bodyFont
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
