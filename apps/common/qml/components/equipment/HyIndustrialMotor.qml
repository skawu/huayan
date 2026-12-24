pragma ComponentBehavior: Bound
import QtQuick

HyIndustrialReadOnlyDevice {
    id: root
    title: "工业电机"
    implicitWidth: 360
    implicitHeight: 180
    graphicSource: "qrc:/assets/primitives/devices/drive/device-motor-industrial-neutral.svg"
    property var current: null
    property var rpm: null
    property var temperature: null
    property var isRunning: null
    readings: [
        { label: "电流", text: root.valueText("current", root.current, "double", "A", "", "") },
        { label: "转速", text: root.valueText("rpm", root.rpm, "double", "RPM", "", "") },
        { label: "温度", text: root.valueText("temperature", root.temperature, "double", "°C", "", "") },
        { label: "运行状态", text: root.valueText("isRunning", root.isRunning, "bool", "", "运行", "停止") }
    ]
}
