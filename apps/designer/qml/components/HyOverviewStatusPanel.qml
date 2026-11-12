import QtQuick
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: panelRoot
    property string title: "系统状态"
    property var rows: []
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"
    radius: 12
    color: tokens.shadowColorBase
    border.width: 1
    border.color: tokens.pageSurfacePanel
    layer.enabled: true
    layer.effect: DropShadow {
        horizontalOffset: 0; verticalOffset: 4; radius: 16; samples: 17
        color: "#000000"; opacity: 0.45
    }
    layer.samples: 2
    // 顶部渐变高光线
    Rectangle {
        anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right
        height: 1; radius: 1
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: "#00ffffff" }
            GradientStop { position: 0.3; color: "#40a0c080" }
            GradientStop { position: 0.7; color: "#40a0c080" }
            GradientStop { position: 1.0; color: "#00ffffff" }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 12

        Text {
            text: panelRoot.title
            color: tokens.pageTextPrimary
            font.pixelSize: 17
            font.bold: true
            font.family: headingFontFamily
        }

        ColumnLayout {
            spacing: 12
            Repeater {
                model: panelRoot.rows
                delegate: RowLayout {
                    spacing: 10
                    property bool isBadge: !!modelData.isBadge
                    Rectangle {
                        Layout.preferredWidth: isBadge ? Math.max(48, badgeText.implicitWidth + 16) : 10
                        Layout.preferredHeight: isBadge ? 20 : 10
                        radius: isBadge ? 4 : 5
                        color: modelData.dotColor
                        visible: !modelData.hideDot
                        Text {
                            id: badgeText
                            anchors.centerIn: parent
                            visible: isBadge
                            text: modelData.value
                            color: tokens.pageSurfaceDeep
                            font.pixelSize: 11
                            font.bold: true
                            font.family: bodyFontFamily
                        }
                    }
                    Text {
                        text: modelData.label
                        color: tokens.pageTextSecondary
                        font.pixelSize: 13
                        font.family: bodyFontFamily
                        Layout.preferredWidth: 90
                    }
                    Text {
                        text: isBadge ? "" : modelData.value
                        color: tokens.pageTextPrimary
                        font.pixelSize: 13
                        font.bold: true
                        font.family: bodyFontFamily
                    }
                    Item { Layout.fillWidth: true }
                }
            }
        }
    }
}
