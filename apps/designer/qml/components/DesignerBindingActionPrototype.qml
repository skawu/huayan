pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: "#0b1320"
    property color panel: "#101a26"
    property color panelAlt: "#162332"
    property color panelSoft: "#1b2c3d"
    property color border: "#23425f"
    property color ink: "#e6f0fb"
    property color muted: "#8da5bf"
    property color accent: "#20c997"
    property color highlight: "#4eb2ff"
    property string headingFont: "Bahnschrift"
    property string bodyFont: "Segoe UI"
    property string monoFont: "Cascadia Mono"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 56
            color: panel
            border.width: 1
            border.color: border
            RowLayout { anchors.fill: parent; anchors.margins: 12; spacing: 10
                Label { text: "绑定与动作编辑器"; color: ink; font.pixelSize: 20; font.bold: true; font.family: headingFont }
                Label { text: "当前对象：1#皮带机图元 / BeltConveyorWidget"; color: highlight; font.pixelSize: 13; font.family: monoFont }
                Item { Layout.fillWidth: true }
                ActionButton { text: "校验绑定" }
                ActionButton { text: "模拟执行" }
                ActionButton { text: "应用"; fill: accent; textColor: "#061018" }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            Rectangle {
                Layout.preferredWidth: 280
                Layout.fillHeight: true
                color: panel
                border.width: 1
                border.color: border
                ColumnLayout { anchors.fill: parent; anchors.margins: 10; spacing: 8
                    Label { text: "对象层级"; color: ink; font.pixelSize: 16; font.bold: true; font.family: headingFont }
                    TreeItem { level: 0; text: "总览画面"; active: false }
                    TreeItem { level: 1; text: "系统状态面板"; active: false }
                    TreeItem { level: 1; text: "1#皮带机图元"; active: true }
                    TreeItem { level: 2; text: "运行状态灯"; active: false }
                    TreeItem { level: 2; text: "带速文本"; active: false }
                    TreeItem { level: 2; text: "控制按钮组"; active: false }
                    TreeItem { level: 1; text: "2#皮带机图元"; active: false }
                    TreeItem { level: 1; text: "报警列表"; active: false }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 150; radius: 8; color: panelAlt; border.width: 1; border.color: border
                        Text { anchors.fill: parent; anchors.margins: 10; text: "对象摘要\n类型：IndustrialConveyorSegment\n模型：皮带机模型\n实例：Belt101\n绑定：5 条\n动作：3 条"; color: muted; font.pixelSize: 12; font.family: bodyFont; wrapMode: Text.WordWrap }
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 8

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 290
                    color: panel
                    border.width: 1
                    border.color: border
                    ColumnLayout { anchors.fill: parent; anchors.margins: 10; spacing: 6
                        RowLayout { Layout.fillWidth: true; Label { text: "属性绑定"; color: ink; font.pixelSize: 16; font.bold: true; font.family: headingFont } Item { Layout.fillWidth: true } Label { text: "规则模式：枚举 + 表达式"; color: highlight; font.pixelSize: 12; font.family: monoFont } }
                        BindingRow { prop: "颜色"; source: "Belt101.runState / faultState"; rule: "故障=true→红色；运行=true→绿色；停止→灰色"; active: true }
                        BindingRow { prop: "文本"; source: "Belt101.displayName"; rule: "显示设备名称" }
                        BindingRow { prop: "可见性"; source: "Belt101.visible"; rule: "false 时隐藏" }
                        BindingRow { prop: "可用性"; source: "Belt101.permission.control"; rule: "无权限时禁用控制按钮" }
                        BindingRow { prop: "状态图标"; source: "Belt101.status"; rule: "running/fault/stopped 映射图标" }
                        BindingRow { prop: "带速文本"; source: "Belt101.beltSpeed"; rule: "保留 2 位小数，单位 m/s" }
                        Item { Layout.fillHeight: true }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: panel
                    border.width: 1
                    border.color: border
                    ColumnLayout { anchors.fill: parent; anchors.margins: 10; spacing: 8
                        Label { text: "动作链编排"; color: ink; font.pixelSize: 16; font.bold: true; font.family: headingFont }
                        RowLayout { Layout.fillWidth: true; spacing: 8
                            TriggerCard { title: "触发源"; value: "单击"; note: "1#皮带机图元" }
                            FlowArrow {}
                            ActionCard { indexText: "1"; title: "权限检查"; note: "control.belt.start" }
                            FlowArrow {}
                            ActionCard { indexText: "2"; title: "打开详情弹窗"; note: "BeltDetailPanel" }
                            FlowArrow {}
                            ActionCard { indexText: "3"; title: "写入启动命令"; note: "Belt101.startCommand=true" }
                            FlowArrow {}
                            ActionCard { indexText: "4"; title: "联动视频"; note: "Camera101" }
                        }
                        Rectangle { Layout.fillWidth: true; Layout.fillHeight: true; radius: 8; color: "#0f1b27"; border.width: 1; border.color: "#1e3448"
                            Text { anchors.fill: parent; anchors.margins: 10; text: "执行策略\n- 执行前弹出二次确认\n- 命令写入超时：3000ms\n- 成功后写操作日志\n- 失败时弹出错误并保留动作上下文\n- 报警触发时禁止启动命令"; color: muted; font.pixelSize: 12; font.family: bodyFont; wrapMode: Text.WordWrap }
                        }
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 330
                Layout.fillHeight: true
                color: panel
                border.width: 1
                border.color: border
                ColumnLayout { anchors.fill: parent; anchors.margins: 10; spacing: 8
                    Label { text: "规则 Inspector"; color: ink; font.pixelSize: 16; font.bold: true; font.family: headingFont }
                    InspectLine { label: "当前项"; value: "颜色绑定" }
                    InspectLine { label: "目标属性"; value: "fillColor" }
                    InspectLine { label: "数据源"; value: "Belt101.faultState" }
                    InspectLine { label: "规则类型"; value: "枚举映射" }
                    InspectLine { label: "默认值"; value: "#6b7886" }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 150; radius: 8; color: panelAlt; border.width: 1; border.color: border
                        Text { anchors.fill: parent; anchors.margins: 10; text: "规则预览\ntrue  → #ef5350 故障红\nfalse + run=true → #24d18b 运行绿\nfalse + run=false → #6b7886 停止灰"; color: muted; font.pixelSize: 12; font.family: monoFont; wrapMode: Text.WordWrap }
                    }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 132; radius: 8; color: "#1c242b"; border.width: 1; border.color: "#f2b84b"
                        Text { anchors.fill: parent; anchors.margins: 10; text: "校验结果\n✓ 数据源存在\n✓ 类型匹配 bool\n△ 动作链第 3 步需要二次确认\n✓ 联动视频 Camera101 已配置"; color: "#ffd27a"; font.pixelSize: 12; font.family: bodyFont; wrapMode: Text.WordWrap }
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }

    component ActionButton: Rectangle { property string text: ""; property color fill: panelSoft; property color textColor: ink; implicitWidth: 88; implicitHeight: 32; radius: 5; color: fill; border.width: 1; border.color: border; Text { anchors.centerIn: parent; text: parent.text; color: parent.textColor; font.pixelSize: 12; font.bold: true; font.family: bodyFont } }
    component TreeItem: Rectangle { property int level: 0; property string text: ""; property bool active: false; Layout.fillWidth: true; implicitHeight: 28; radius: 5; color: active ? panelSoft : "transparent"; border.width: active ? 1 : 0; border.color: highlight; Text { x: 8 + level * 18; anchors.verticalCenter: parent.verticalCenter; text: (level === 0 ? "▸ " : "  └ ") + parent.text; color: active ? ink : muted; font.pixelSize: 12; font.bold: active; font.family: bodyFont } }
    component BindingRow: Rectangle { property string prop; property string source; property string rule; property bool active: false; Layout.fillWidth: true; implicitHeight: 34; color: active ? "#153a54" : "#0f1b27"; border.width: 1; border.color: active ? highlight : "#1e3448"; Row { anchors.fill: parent; anchors.leftMargin: 10; spacing: 10; Cell { text: prop; w: 78 } Cell { text: source; w: 230; mono: true } Cell { text: rule; w: 520 } } }
    component Cell: Text { property int w: 100; property bool mono: false; width: w; text: ""; color: ink; font.pixelSize: 12; font.family: mono ? root.monoFont : root.bodyFont; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
    component TriggerCard: Rectangle { property string title; property string value; property string note; Layout.fillWidth: true; Layout.preferredHeight: 106; radius: 8; color: panelAlt; border.width: 1; border.color: highlight; Column { anchors.fill: parent; anchors.margins: 10; spacing: 5; Text { text: title; color: muted; font.pixelSize: 11; font.family: bodyFont } Text { text: value; color: ink; font.pixelSize: 18; font.bold: true; font.family: headingFont } Text { text: note; color: highlight; font.pixelSize: 11; font.family: monoFont } } }
    component ActionCard: Rectangle { property string indexText; property string title; property string note; Layout.fillWidth: true; Layout.preferredHeight: 106; radius: 8; color: "#0f1b27"; border.width: 1; border.color: border; Column { anchors.fill: parent; anchors.margins: 10; spacing: 5; Text { text: "步骤 " + indexText; color: highlight; font.pixelSize: 11; font.family: monoFont } Text { text: title; color: ink; font.pixelSize: 15; font.bold: true; font.family: headingFont } Text { text: note; color: muted; font.pixelSize: 11; font.family: monoFont; elide: Text.ElideRight } } }
    component FlowArrow: Text { text: "→"; color: highlight; font.pixelSize: 24; font.bold: true; Layout.alignment: Qt.AlignVCenter }
    component InspectLine: Rectangle { property string label: ""; property string value: ""; Layout.fillWidth: true; implicitHeight: 30; color: "transparent"; RowLayout { anchors.fill: parent; Label { text: label; color: muted; font.pixelSize: 12; Layout.preferredWidth: 82; font.family: bodyFont } Label { text: value; color: ink; font.pixelSize: 12; Layout.fillWidth: true; font.family: monoFont; elide: Text.ElideRight } } }
}
