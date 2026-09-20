pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// T6-1 提取：离线/在线模式状态栏（原 HyDesignerWindow.qml 的 modeStatusBar）
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: modeStatusBar
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.bottom: parent.bottom
    height: 20
    color: tokens.colorBgBase
    visible: designerState !== "welcome" && designerState !== "overview"

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: 4

        Rectangle {
            Layout.preferredWidth: 8
            Layout.preferredHeight: 8
            radius: 4
            color: modeColor
        }

        Text {
            text: modeStatusMessage
            color: tokens.pageTextNeutral
            font.pixelSize: 10
            font.family: "Segoe UI"
        }

        Item { Layout.fillWidth: true }

        Text {
            text: "V0.1 — target: separated deployment"
            color: tokens.pageTextNeutral
            font.pixelSize: 9
            font.family: "Segoe UI"
        }
    }

    ToolTip {
        parent: modeStatusBar
        visible: ma.containsMouse
        text: "V0.1 operates in offline (local-design-only) mode.\nOnline mode requires Runtime Backend connection (V0.2+)."
        delay: 300
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: designerWindow.toggleDesignerMode()
    }
}
