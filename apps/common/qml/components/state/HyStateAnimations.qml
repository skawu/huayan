pragma ComponentBehavior: Bound

import QtQuick

pragma Singleton
QtObject {
    function createColorTransition(target, fromColor, toColor, duration) {
        return Qt.createQmlObject('import QtQuick; ColorAnimation { from: "' + fromColor + '"; to: "' + toColor + '"; duration: ' + duration + '; easing.type: Easing.InOutQuad }', target)
    }

    function createFlashAnimation(target, flashColor, intervalMs) {
        return Qt.createQmlObject('import QtQuick; SequentialAnimation { ColorAnimation { to: "' + flashColor + '"; duration: ' + (intervalMs/2) + ' } ColorAnimation { to: "transparent"; duration: ' + (intervalMs/2) + ' } loops: Animation.Infinite }', target)
    }

    function createBreathAnimation(target, breathColor, intervalMs) {
        return Qt.createQmlObject('import QtQuick; SequentialAnimation { NumberAnimation { target: ' + target + '; property: "opacity"; to: 0.4; duration: ' + (intervalMs/2) + '; easing.type: Easing.InOutSine } NumberAnimation { target: ' + target + '; property: "opacity"; to: 1.0; duration: ' + (intervalMs/2) + '; easing.type: Easing.InOutSine } loops: Animation.Infinite }', target)
    }
}