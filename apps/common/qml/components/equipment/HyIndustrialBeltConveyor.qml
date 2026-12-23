pragma ComponentBehavior: Bound
import QtQuick

HyIndustrialReadOnlyDevice {
    id: root
    title: "带式输送机"
    implicitWidth: 420
    implicitHeight: 180
    graphicSource: "qrc:/assets/primitives/devices/material/device-belt-conveyor-industrial-neutral.svg"
    property var speed: null
    property var deviation: null
    property var isRunning: null
    readings: [
        { label: "带速", text: root.valueText("speed", root.speed, "double", "m/s", "", "") },
        { label: "跑偏状态", text: root.valueText("deviation", root.deviation, "bool", "", "跑偏", "未跑偏") },
        { label: "运行状态", text: root.valueText("isRunning", root.isRunning, "bool", "", "运行", "停止") }
    ]
}
