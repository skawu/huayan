pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 6

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 30
            color: HyPrototypeTheme.tableHeader
            border.width: 1
            border.color: HyPrototypeTheme.border
            Row {
                anchors.fill: parent
                anchors.leftMargin: 10
                spacing: 0
                Text { width: 150; text: "字段名"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.bold: true; font.family: HyPrototypeTheme.bodyFont; verticalAlignment: Text.AlignVCenter }
                Text { width: 130; text: "显示名称"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.bold: true; font.family: HyPrototypeTheme.bodyFont; verticalAlignment: Text.AlignVCenter }
                Text { width: 95; text: "数据类型"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.bold: true; font.family: HyPrototypeTheme.bodyFont; verticalAlignment: Text.AlignVCenter }
                Text { width: 70; text: "读写"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.bold: true; font.family: HyPrototypeTheme.bodyFont; verticalAlignment: Text.AlignVCenter }
                Text { width: 70; text: "单位"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.bold: true; font.family: HyPrototypeTheme.bodyFont; verticalAlignment: Text.AlignVCenter }
                Text { width: 90; text: "默认值"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.bold: true; font.family: HyPrototypeTheme.bodyFont; verticalAlignment: Text.AlignVCenter }
                Text { width: 70; text: "必填"; color: HyPrototypeTheme.muted; font.pixelSize: 11; font.bold: true; font.family: HyPrototypeTheme.bodyFont; verticalAlignment: Text.AlignVCenter }
            }
        }

        ListView {
            id: fieldList
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 1
            clip: true

            model: ListModel {
                ListElement { fName: "runState"; fDisplay: "运行状态"; fType: "bool"; fRw: "R"; fUnit: ""; fDef: "false"; fReq: "是"; fActive: false }
                ListElement { fName: "faultState"; fDisplay: "故障状态"; fType: "bool"; fRw: "R"; fUnit: ""; fDef: "false"; fReq: "是"; fActive: false }
                ListElement { fName: "emergencyStop"; fDisplay: "急停状态"; fType: "bool"; fRw: "R"; fUnit: ""; fDef: "false"; fReq: "是"; fActive: false }
                ListElement { fName: "beltSpeed"; fDisplay: "带速"; fType: "double"; fRw: "R"; fUnit: "m/s"; fDef: "0.00"; fReq: "是"; fActive: true }
                ListElement { fName: "motorCurrent"; fDisplay: "电流"; fType: "double"; fRw: "R"; fUnit: "A"; fDef: "0.0"; fReq: "是"; fActive: false }
                ListElement { fName: "bearingTemp"; fDisplay: "温度"; fType: "double"; fRw: "R"; fUnit: "℃"; fDef: "25"; fReq: "否"; fActive: false }
                ListElement { fName: "startCommand"; fDisplay: "启动命令"; fType: "bool"; fRw: "W"; fUnit: ""; fDef: "false"; fReq: "是"; fActive: false }
                ListElement { fName: "stopCommand"; fDisplay: "停止命令"; fType: "bool"; fRw: "W"; fUnit: ""; fDef: "false"; fReq: "是"; fActive: false }
                ListElement { fName: "resetCommand"; fDisplay: "复位命令"; fType: "bool"; fRw: "W"; fUnit: ""; fDef: "false"; fReq: "否"; fActive: false }
            }

            delegate: HyModelFieldRow {
                required property string fName
                required property string fDisplay
                required property string fType
                required property string fRw
                required property string fUnit
                required property string fDef
                required property string fReq
                required property bool fActive
                required property int index

                width: fieldList.width
                fieldName: fName
                displayName: fDisplay
                dataType: fType
                rw: fRw
                unit: fUnit
                defaultVal: fDef
                requiredText: fReq
                active: fActive

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        var m = fieldList.model
                        for (var i = 0; i < m.count; i++)
                            m.setProperty(i, "fActive", false)
                        m.setProperty(index, "fActive", true)
                    }
                }
            }
        }
    }
}
