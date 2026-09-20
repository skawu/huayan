pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import "../../../../designer/qml/prototype"

import "../../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    property string title: "转载点"
    property string status: "运行"
    property color fill: HyPrototypeTheme.success

    enum State {
        Running,
        Fault,
        Stopped
    }

    property int runState: HyTransferPointItem.Running

    width: 142
    height: 100
    radius: HyPrototypeTheme.radiusLg
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border
    scale: mouseArea.containsMouse ? 1.05 : 1.0
    opacity: mouseArea.containsMouse ? 0.92 : 1.0

    Behavior on scale { NumberAnimation { duration: 120 } }
    Behavior on opacity { NumberAnimation { duration: 120 } }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 12
        text: root.title
        color: HyPrototypeTheme.ink
        font.pixelSize: 14
        font.bold: true
    }

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 58
        width: 70
        height: 24
        radius: 12
        color: root.fill

        Text {
            anchors.centerIn: parent
            text: root.status
            color: tokens.pageSurfaceDeep
            font.pixelSize: 12
            font.bold: true
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
    }
}
