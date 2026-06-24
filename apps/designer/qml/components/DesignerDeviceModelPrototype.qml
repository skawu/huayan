pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"
import "../prototype/device-model/components"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgDark

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 50
            color: HyPrototypeTheme.panel
            border.width: 1
            border.color: HyPrototypeTheme.border
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 10
                Label { text: "设备模型编辑器"; color: HyPrototypeTheme.ink; font.pixelSize: 20; font.bold: true; font.family: HyPrototypeTheme.headingFont }
                Label { text: "皮带机模型 / BeltConveyorModel"; color: HyPrototypeTheme.highlight; font.pixelSize: 13; font.family: HyPrototypeTheme.monoFont }
                Item { Layout.fillWidth: true }

                Repeater {
                    model: ["新建模型", "复制模板", "校验", "保存模型"]
                    delegate: Rectangle {
                        required property string modelData
                        implicitWidth: 86
                        implicitHeight: 30
                        radius: 5
                        color: btnHover.hovered ? HyPrototypeTheme.panel : HyPrototypeTheme.panelSoft
                        border.width: 1
                        border.color: HyPrototypeTheme.border
                        HoverHandler { id: btnHover }
                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: HyPrototypeTheme.ink
                            font.pixelSize: 12
                            font.bold: true
                            font.family: HyPrototypeTheme.bodyFont
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            HyDeviceTreePanel {
                Layout.preferredWidth: 260
                Layout.fillHeight: true
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 8

                HyModelSummaryBar {
                    Layout.fillWidth: true
                    implicitHeight: 88
                }

                HyModelSubTabBar {
                    Layout.fillWidth: true
                    implicitHeight: 34
                }

                HyModelFieldTable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }

                HyTemplatePanels {
                    Layout.fillWidth: true
                    implicitHeight: 122
                }
            }

            HyModelInspector {
                Layout.preferredWidth: 310
                Layout.fillHeight: true
            }
        }
    }
}
