pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    Layout.fillWidth: true
    Layout.fillHeight: true
    color: HyPrototypeTheme.bgLight
    border.width: 1
    border.color: HyPrototypeTheme.borderLight

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 6

        Label {
            text: "数据预览"
            color: HyPrototypeTheme.textPrimary
            font.pixelSize: 16
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 30
            color: HyPrototypeTheme.tableHeaderBg
            border.width: 1
            border.color: HyPrototypeTheme.borderLight

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                spacing: 0

                HeaderCell { text: "序号"; Layout.preferredWidth: 46 }
                HeaderCell { text: "设备"; Layout.preferredWidth: 80 }
                HeaderCell { text: "点位编号"; Layout.preferredWidth: 100 }
                HeaderCell { text: "描述"; Layout.fillWidth: true }
                HeaderCell { text: "数据类型"; Layout.preferredWidth: 72 }
                HeaderCell { text: "协议"; Layout.preferredWidth: 72 }
                HeaderCell { text: "地址"; Layout.preferredWidth: 80 }
                HeaderCell { text: "单位"; Layout.preferredWidth: 48 }
                HeaderCell { text: "读写"; Layout.preferredWidth: 52 }
                HeaderCell { text: "告警"; Layout.preferredWidth: 52 }
                HeaderCell { text: "操作"; Layout.preferredWidth: 72 }
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 1

            model: ListModel {
                ListElement { device: "Belt101"; name: "runState"; desc: "1#皮带运行状态"; ptype: "bool"; proto: "Modbus"; addr: "40001"; unit: "-"; rw: "R"; alarm: "无"; act: true }
                ListElement { device: "Belt101"; name: "beltSpeed"; desc: "1#皮带带速"; ptype: "double"; proto: "Modbus"; addr: "40002"; unit: "m/s"; rw: "R"; alarm: "高高限"; act: false }
                ListElement { device: "Belt101"; name: "motorCurrent"; desc: "1#皮带电流"; ptype: "double"; proto: "Modbus"; addr: "40003"; unit: "A"; rw: "R"; alarm: "高限"; act: false }
                ListElement { device: "Belt102"; name: "faultState"; desc: "2#皮带故障"; ptype: "bool"; proto: "Modbus"; addr: "40011"; unit: "-"; rw: "R"; alarm: "触发"; act: false }
                ListElement { device: "Pump201"; name: "pressure"; desc: "水泵压力"; ptype: "double"; proto: "MQTT"; addr: "pump/201/p"; unit: "MPa"; rw: "R"; alarm: "低限"; act: false }
                ListElement { device: "Camera301"; name: "online"; desc: "摄像头在线"; ptype: "bool"; proto: "MQTT"; addr: "cam/301/on"; unit: "-"; rw: "R"; alarm: "离线"; act: false }
            }

            delegate: HyPointPreviewRow {
                required property string device
                required property string name
                required property string desc
                required property string ptype
                required property string proto
                required property string addr
                required property string unit
                required property string rw
                required property string alarm
                required property bool act

                rowIndex: index
                device: device
                name: name
                desc: desc
                type: ptype
                proto: proto
                addr: addr
                unit: unit
                rw: rw
                alarm: alarm
                active: act
            }
        }

        component HeaderCell: Text {
            property int w: 80
            implicitWidth: w
            text: ""
            color: HyPrototypeTheme.textSecondary
            font.pixelSize: 11
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
            verticalAlignment: Text.AlignVCenter
        }
    }
}
