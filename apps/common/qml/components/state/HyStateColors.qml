pragma ComponentBehavior: Bound

import QtQuick

pragma Singleton
QtObject {
    readonly property color runningColor: "#4CAF50"
    readonly property color stoppedColor: "#9E9E9E"
    readonly property color alarmColor: "#F44336"
    readonly property color offlineColor: "#FFC107"
    readonly property color dataExpiredColor: "#FF9800"

    readonly property color runningBackground: "#E8F5E9"
    readonly property color stoppedBackground: "#F5F5F5"
    readonly property color alarmBackground: "#FFEBEE"
    readonly property color offlineBackground: "#FFF8E1"
    readonly property color dataExpiredBackground: "#FFF3E0"

    readonly property color runningText: "#1B5E20"
    readonly property color stoppedText: "#616161"
    readonly property color alarmText: "#B71C1C"
    readonly property color offlineText: "#F57F17"
    readonly property color dataExpiredText: "#E65100"

    function color(state) {
        switch(state) {
            case 0: return runningColor
            case 1: return stoppedColor
            case 2: return alarmColor
            case 3: return offlineColor
            case 4: return dataExpiredColor
            default: return runningColor
        }
    }

    function backgroundColor(state) {
        switch(state) {
            case 0: return runningBackground
            case 1: return stoppedBackground
            case 2: return alarmBackground
            case 3: return offlineBackground
            case 4: return dataExpiredBackground
            default: return runningBackground
        }
    }

    function textColor(state) {
        switch(state) {
            case 0: return runningText
            case 1: return stoppedText
            case 2: return alarmText
            case 3: return offlineText
            case 4: return dataExpiredText
            default: return runningText
        }
    }
}