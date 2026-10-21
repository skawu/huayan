pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// T6-1 提取：总览页（原 HyDesignerWindow.qml 的 overviewPage）
import "../../../common/qml/theme" as SharedTokens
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
    readonly property var designerWindow: QtObject {
        property color ink: tokens.pageTextPrimary
        property color mutedInk: tokens.pageTextSecondary
        property color panel: tokens.colorBgBase
        property color panelAlt: tokens.shadowColorBase
        property color panelSoft: tokens.pageSurfaceRaised
        property color border: tokens.pageSurfacePanelRaised
        property color accent: tokens.pageAccentStrong
        property color highlight: tokens.pageAccentPrimary
        property string headingFont: "Segoe UI"
        property string bodyFont: "Segoe UI"
        property string monoFont: "Cascadia Mono"
    }
    signal backToWelcomeRequested()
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

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            DesignerOverviewScene {
                id: overviewScene
                anchors.centerIn: parent
                width: 1920
                height: 1080
                scale: Math.min(parent.width / 1920, parent.height / 1080)
                inkColor: designerWindow.ink
                mutedInkColor: designerWindow.mutedInk
                panelColor: designerWindow.panel
                panelAltColor: designerWindow.panelAlt
                panelSoftColor: designerWindow.panelSoft
                borderColor: designerWindow.border
                accentColor: designerWindow.accent
                highlightColor: designerWindow.highlight
                headingFontFamily: designerWindow.headingFont
                bodyFontFamily: designerWindow.bodyFont
                monoFontFamily: designerWindow.monoFont
            }
        }
    }
}
