pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// T6-1 提取：总览页（原 HyDesignerWindow.qml 的 overviewPage）
import "../../../common/qml/theme" as SharedTokens
import "../prototype/overview/components"
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    anchors.fill: parent
    clip: true

    // 自给宿主上下文：本页原从 HyDesignerWindow 作用域解析 panel/border/highlight/
    // muted/designerWindow（T6-1 提取残留耦合）。壳层页面路由器实例化时不存在该
    // 作用域（ReferenceError + 颜色失效），在此给出与原型评审应用同源的默认值，
    // 使页面在任意宿主下自洽渲染（#1177 第一阶段：页面可独立体验）。
    readonly property color panel: tokens.colorBgBase
    readonly property color border: tokens.pageSurfacePanelRaised
    readonly property color highlight: tokens.pageAccentPrimary
    readonly property color muted: tokens.pageTextSecondary
    signal backToWelcomeRequested()
    // 驾驶舱前进出口：新建工程后用户需要明确的下一步（进入画面编辑 / 组件库）。
    signal openCanvasRequested()
    signal openLibraryRequested()
    property string designerState: "overview"
    color: Qt.darker(panel, 1.08)

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Back button bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 40
            color: panel
            border.width: 1
            border.color: border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 8

                Button {
                    text: "← 回到欢迎页"
                    implicitHeight: 28
                    flat: true
                    contentItem: Text {
                        text: parent.text
                        color: highlight
                        font.pixelSize: 12
                        font.family: "Segoe UI"
                    }
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? tokens.pageSurfacePanelRaised : "transparent"
                    }
                    onClicked: {
                        designerState = "welcome"
                        backToWelcomeRequested()
                    }
                }

                Button {
                    text: "绑定与动作"
                    implicitHeight: 28
                    flat: true
                    contentItem: Text {
                        text: parent.text
                        color: highlight
                        font.pixelSize: 12
                        font.family: "Segoe UI"
                    }
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? tokens.pageSurfacePanelRaised : "transparent"
                    }
                    onClicked: baDialog.open()
                }

                Button {
                    text: "→ 进入画面编辑"
                    implicitHeight: 28
                    flat: true
                    contentItem: Text {
                        text: parent.text
                        color: highlight
                        font.pixelSize: 12
                        font.family: "Segoe UI"
                        font.bold: true
                    }
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? tokens.pageSurfacePanelRaised : "transparent"
                    }
                    onClicked: openCanvasRequested()
                }

                Button {
                    text: "组件库"
                    implicitHeight: 28
                    flat: true
                    contentItem: Text {
                        text: parent.text
                        color: highlight
                        font.pixelSize: 12
                        font.family: "Segoe UI"
                    }
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? tokens.pageSurfacePanelRaised : "transparent"
                    }
                    onClicked: openLibraryRequested()
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: "Huayan Designer · 煤矿皮带运输总览"
                    color: muted
                    font.pixelSize: 12
                    font.family: "Segoe UI"
                    font.bold: true
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true

                HyDesignCanvas { anchors.fill: parent }
            }

            HyPropertyPanel {
                Layout.preferredWidth: 300
                Layout.minimumWidth: 240
                Layout.fillHeight: true
            }
        }
    }

    // #1177 U3：把 prototype/binding-action 资产（事件列表 + 动作链配置）以模态
    // 对话框形式接入产品入口，使其在产品内可见（此前仅存在于原型评审 App）。
    // 语义上更贴切的归宿是画面编辑器 P11（有选中对象上下文），此处先在最
    // 高可见性的总览入口暴露，后续可平移到 P11。
    DesignerBindingActionPrototype {
        id: baDialog
    }
}
