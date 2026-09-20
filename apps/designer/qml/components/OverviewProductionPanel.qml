import QtQuick
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: prodPanel
    property var metrics: []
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

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        Text {
            text: "生产统计"
            color: tokens.pageTextPrimary
            font.pixelSize: 17
            font.bold: true
            font.family: headingFontFamily
        }

        ColumnLayout {
            spacing: 10
            Repeater {
                model: prodPanel.metrics
                delegate: RowLayout {
                    spacing: 10
                    Text {
                        text: modelData.label
                        color: tokens.pageTextSecondary
                        font.pixelSize: 13
                        font.family: bodyFontFamily
                        Layout.preferredWidth: 90
                    }
                    Text {
                        text: modelData.value
                        color: tokens.pageAccentLight
                        font.pixelSize: 13
                        font.bold: true
                        font.family: monoFontFamily
                    }
                }
            }
        }
    }
}
