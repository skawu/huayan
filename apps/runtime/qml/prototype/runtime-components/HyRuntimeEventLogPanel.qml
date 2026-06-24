pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../../designer/qml/prototype"

Rectangle {
    id: root

    Layout.fillWidth: true
    implicitHeight: 92
    color: HyPrototypeTheme.bgTopbar
    border.width: 1
    border.color: HyPrototypeTheme.border

    property list<var> logModel: [
        { timestamp: "10:24:01", operation: "操作", user: "engineer", description: "启动 1#皮带机 成功" },
        { timestamp: "10:24:05", operation: "报警", user: "",            description: "2#转载点 堵塞预警" },
        { timestamp: "10:24:08", operation: "联动", user: "",            description: "Camera102 已打开" },
        { timestamp: "10:24:12", operation: "趋势", user: "",            description: "1#皮带机带速刷新 2.35 m/s" }
    ]

    ListView {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.spacingSm
        clip: true
        model: root.logModel
        spacing: 2

        delegate: Text {
            required property var modelData
            text: modelData.timestamp + "  " + modelData.operation + "  " + modelData.user + "  " + modelData.description
            color: HyPrototypeTheme.ink
            font.pixelSize: 12
            font.family: HyPrototypeTheme.monoFont
        }
    }
}
