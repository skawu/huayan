pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents

ApplicationWindow {
    id: root
    width: 1440
    height: 900
    visible: true
    title: "Huayan Designer"
    color: "#0b1320"

    property color panel: "#101a26"
    property color panelAlt: "#162332"
    property color border: "#23425f"
    property color ink: "#e6f0fb"
    property color muted: "#8da5bf"
    property color accent: "#20c997"
    property color highlight: "#4eb2ff"
    property string bodyFont: "Segoe UI"
    property string headingFont: "Bahnschrift"

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 68
            color: "#0b1219"
            border.width: 1
            border.color: root.border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 12

                Label {
                    text: "Huayan Designer"
                    color: root.ink
                    font.pixelSize: 22
                    font.bold: true
                    font.family: root.headingFont
                }

                Label {
                    text: "Huayan 工程界面"
                    color: root.muted
                    font.pixelSize: 13
                    font.family: root.bodyFont
                }

                Item { Layout.fillWidth: true }

                Label {
                    text: "静态高保真原型 / 不接真实业务数据"
                    color: root.highlight
                    font.pixelSize: 12
                    font.family: root.bodyFont
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 46
            color: root.panel
            border.width: 1
            border.color: root.border

            TabBar {
                id: reviewTabs
                objectName: "reviewTabs"
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                background: Rectangle { color: "transparent" }

                TabButton { text: "设计器总览" }
                TabButton { text: "设备模型编辑器" }
                TabButton { text: "点表导入映射" }
                TabButton { text: "绑定与动作编辑器" }
                TabButton { text: "设备库" }
                TabButton { text: "绑定动作编辑器" }
                TabButton { text: "模板市场" }

                onCurrentIndexChanged: {
                    if (currentIndex == 3) bindingActionDialog.open()
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: reviewTabs.currentIndex

            HyDesignerOverviewPage {}
            DesignerComponents.DesignerDeviceModelPrototype {}
            DesignerComponents.DesignerPointImportPrototype {}
            Item {}  // Tab 4 opens bindingActionDialog
            HyDeviceLibraryPage {}
            HyBindingActionEditorPage {}
            HyTemplateMarketPage {}
        }
    }

    DesignerComponents.DesignerBindingActionPrototype {
        id: bindingActionDialog
    }
}
