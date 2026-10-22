pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."
import "."

Rectangle {
    id: tablePanel
    Layout.fillWidth: true
    Layout.preferredHeight: 290
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    property int selectedIndex: 0

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage
        spacing: HyPrototypeTheme.spacingSm - 2

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: "属性绑定"
                color: HyPrototypeTheme.ink
                font.pixelSize: 16
                font.bold: true
                font.family: HyPrototypeTheme.headingFont
            }
            Item { Layout.fillWidth: true }
            Label {
                text: "规则模式：枚举 + 表达式"
                color: HyPrototypeTheme.highlight
                font.pixelSize: 12
                font.family: HyPrototypeTheme.monoFont
            }
            Label {
                text: "⚠ = 绑定失效（源缺失/类型不匹配）：沿数据质量传播，不伪造有效值"
                color: HyPrototypeTheme.dangerRed
                font.pixelSize: 11
                font.family: HyPrototypeTheme.bodyFont
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 3

            model: ListModel {
                ListElement { prop: "颜色"; source: "Belt101.runState / faultState"; rule: "故障=true→红色；运行=true→绿色；停止→灰色"; active: true; status: "ok" }
                ListElement { prop: "文本"; source: "Belt101.displayName"; rule: "显示设备名称"; active: false; status: "ok" }
                ListElement { prop: "可见性"; source: "Belt101.visible"; rule: "false 时隐藏"; active: false; status: "ok" }
                ListElement { prop: "可用性"; source: "Belt101.permission.control"; rule: "无权限时禁用控制按钮"; active: false; status: "ok" }
                ListElement { prop: "状态图标"; source: "Belt101.status"; rule: "running/fault/stopped 映射图标"; active: false; status: "ok" }
                ListElement { prop: "带速文本"; source: "Belt101.beltSpeed"; rule: "保留 2 位小数，单位 m/s"; active: false; status: "ok" }
                ListElement { prop: "运行时长"; source: "Belt101.runHours（源缺失）"; rule: "类型不匹配 string→int，需显式转换；当前绑定失效"; active: false; status: "invalid" }
            }

            delegate: HyBindingRulesRow {
                required property var model
                required property int index
                prop: model.prop
                source: model.source
                rule: model.rule
                active: model.active
                status: model.status

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        for (var i = 0; i < tablePanel.ListView.view.model.count; ++i)
                            tablePanel.ListView.view.model.setProperty(i, "active", false);
                        tablePanel.ListView.view.model.setProperty(index, "active", true);
                    }
                }
            }

            ScrollBar.vertical: ScrollBar {
                width: 6
                policy: ScrollBar.AsNeeded
            }
        }
    }
}
