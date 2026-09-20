pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property int currentState: 0
    property bool isFlashing: false
    property bool isAcknowledged: false
    property real flashInterval: 500

    Rectangle {
        id: overlay
        anchors.fill: parent
        color: "transparent"
        radius: parent.radius || 0
        opacity: 0.15
        visible: currentState >= 2

        states: [
            State { name: "alarm"; when: currentState === 2 && !isAcknowledged
                PropertyChanges { target: overlay; color: ThemeTokens.pageDanger; visible: true } },
            State { name: "offline"; when: currentState === 3
                PropertyChanges { target: overlay; color: ThemeTokens.pageWarningAmber; visible: true } },
            State { name: "expired"; when: currentState === 4
                PropertyChanges { target: overlay; color: ThemeTokens.colorWarning; visible: true } },
            State { name: "normal"; when: currentState <= 1
                PropertyChanges { target: overlay; color: "transparent"; visible: false } }
        ]

        transitions: [
            Transition { from: "*"; to: "alarm"; ColorAnimation { duration: 200 } },
            Transition { from: "alarm"; to: "normal"; ColorAnimation { duration: 500 } },
            Transition { from: "*"; to: "offline"; ColorAnimation { duration: 400 } }
        ]

        SequentialAnimation on opacity {
            running: isFlashing && !isAcknowledged
            loops: Animation.Infinite
            NumberAnimation { to: 0.3; duration: 250; easing.type: Easing.InOutQuad }
            NumberAnimation { to: 0.15; duration: 250; easing.type: Easing.InOutQuad }
        }
    }
}