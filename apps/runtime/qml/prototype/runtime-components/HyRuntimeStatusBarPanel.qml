pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../../designer/qml/prototype"

import "../../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens
    id: root

    property string systemTitle: { i18n.translationVersion; return i18n.translate("app.name"); }
    property int alarmCount: 5
    property string currentTime: "2026/06/24 10:24:36"
    property string connectionText: { i18n.translationVersion; return i18n.translate("status.connected"); }
    property color statusDotColor: tokens.colorSuccess

    Layout.fillWidth: true
    implicitHeight: 64
    color: HyPrototypeTheme.bgTopbar
    border.width: 1
    border.color: HyPrototypeTheme.border

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: HyPrototypeTheme.spacingLg
        anchors.rightMargin: HyPrototypeTheme.spacingLg
        spacing: HyPrototypeTheme.spacingLg

        // 1. Project name label (left, bold)
        Label {
            text: root.systemTitle
            color: HyPrototypeTheme.ink
            font.pixelSize: 22
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        // 2. Status indicator: colored circle dot
        Rectangle {
            id: statusDot
            Layout.preferredWidth: 12
            Layout.preferredHeight: 12
            radius: width / 2
            color: root.statusDotColor
            Layout.alignment: Qt.AlignVCenter
        }

        // 3. Alarm count: red circle + number
        RowLayout {
            spacing: 6
            Layout.alignment: Qt.AlignVCenter

            Rectangle {
                Layout.preferredWidth: 20
                Layout.preferredHeight: 20
                radius: width / 2
                color: tokens.colorDanger
            }

            Label {
                text: root.alarmCount.toString()
                color: HyPrototypeTheme.ink
                font.pixelSize: 14
                font.bold: true
                font.family: HyPrototypeTheme.bodyFont
            }
        }

        Item { Layout.fillWidth: true }

        // 4. System time
        Label {
            text: root.currentTime
            color: HyPrototypeTheme.ink
            font.pixelSize: 14
            font.family: HyPrototypeTheme.monoFont
        }

        // 5. Connection status
        Label {
            text: root.connectionText
            color: HyPrototypeTheme.muted
            font.pixelSize: 13
            font.family: HyPrototypeTheme.bodyFont
        }
    }
}
