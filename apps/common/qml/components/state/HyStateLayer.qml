pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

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
                PropertyChanges { target: overlay; color: HyThemeTokens.pageDanger; visible: true } },
            State { name: "offline"; when: currentState === 3
                PropertyChanges { target: overlay; color: HyThemeTokens.pageWarningAmber; visible: true } },
            State { name: "expired"; when: currentState === 4
                PropertyChanges { target: overlay; color: HyThemeTokens.colorWarning; visible: true } },
            State { name: "normal"; when: currentState <= 1
                PropertyChanges { target: overlay; color: "transparent"; visible: false } }
        ]

        transitions: [
            Transition { from: "*"; to: "alarm"; ColorAnimation { duration: 200 } },
            Transition { from: "alarm"; to: "normal"; ColorAnimation { duration: 500 } },
            Transition { from: "*"; to: "offline"; ColorAnimation { duration: 400 } }
        ]

        // 显式动画（非值源）：`opacity: 0.15` 是本属性的绑定（非闪烁时的暗底值），而 QML 规定
        // **值源与绑定不可并存**（qmllint `duplicate-property-binding`）⇒ 原 `SequentialAnimation on
        // opacity` 会静默禁用其中之一（闪烁动画或暗底初值）。改显式动画后二者同时成立（D121-b=A）。
        SequentialAnimation {
            running: isFlashing && !isAcknowledged
            loops: Animation.Infinite
            NumberAnimation { target: overlay; property: "opacity"; to: 0.3; duration: 250; easing.type: Easing.InOutQuad }
            NumberAnimation { target: overlay; property: "opacity"; to: 0.15; duration: 250; easing.type: Easing.InOutQuad }
        }
    }
}