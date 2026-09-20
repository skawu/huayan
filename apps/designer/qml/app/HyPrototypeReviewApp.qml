// ─────────────────────────────────────────────────────────────────────────────
// CLASSIFICATION: prototype-review / non-production
//   TD-05 / #2717（HR-06 Authority 冻结）：本文件仅用于原型评审证据采集，
//   **不是** Designer 生产壳/生产入口，不得进入产品出厂路径。
//   生产 QML AUTHORITY = qrc:/apps/designer/qml/app/HyDesignerApp.qml
// ─────────────────────────────────────────────────────────────────────────────
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents
import "../../../runtime/qml/app" as RuntimeApp

import "../../../common/qml/theme" as SharedTokens
ApplicationWindow {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root
    width: 1440
    height: 900
    visible: true
    title: "Huayan Designer"
    color: tokens.pageSurfaceDeep

    property color panel: tokens.colorBgBase
    property color panelAlt: tokens.shadowColorBase
    property color border: tokens.pageSurfacePanelRaised
    property color ink: tokens.pageTextPrimary
    property color muted: tokens.pageTextSecondary
    property color accent: tokens.pageAccentStrong
    property color highlight: tokens.pageAccentPrimary
    property string bodyFont: "Segoe UI"
    property string headingFont: "Segoe UI"

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 68
            color: tokens.pageSurfaceDeep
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
                TabButton { text: "Runtime 总览" }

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
            Item {}
            RuntimeApp.HyRuntimeOverviewPrototype {}
        }
    }

    DesignerComponents.DesignerBindingActionPrototype {
        id: bindingActionDialog
    }
}
