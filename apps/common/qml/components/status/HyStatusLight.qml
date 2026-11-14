pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Item {
    id: root

    property string label: ""
    property string state: "normal"
    property bool showLabel: false
    property url iconSource: "qrc:/assets/primitives/status/status-normal.svg"
    property color textColor: HyThemeTokens.colorTextPrimary
    property int dotSize: 12

    width: showLabel ? 110 : dotSize
    height: dotSize + 8

    readonly property color stateColor: {
        if (state === "alarm" || state === "danger") return HyThemeTokens.colorDanger
        if (state === "warning" || state === "stopped") return HyThemeTokens.colorWarning
        if (state === "offline" || state === "disabled") return HyThemeTokens.statusText
        return HyThemeTokens.colorSuccess
    }

    Row {
        anchors.fill: parent
        anchors.leftMargin: 2
        spacing: 10
        clip: true

        // Status dot per skill pattern: simple Rectangle + Behavior on color
        Rectangle {
            width: root.dotSize
            height: root.dotSize
            radius: root.dotSize / 2
            color: root.stateColor
            anchors.verticalCenter: parent.verticalCenter

            Behavior on color {
                ColorAnimation { duration: 200 }
            }
        }

        Text {
            visible: root.showLabel
            anchors.verticalCenter: parent.verticalCenter
            text: root.label
            color: root.textColor
            font.pixelSize: 12
            font.family: "Noto Sans SC"
        }
    }
}
