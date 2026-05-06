Item {
    id: root

    property string source: ""
    property string target: ""
    property string status: "active"
    property string value: ""
    property string unit: ""

    implicitHeight: 48

    RowLayout {
        anchors.fill: parent
        spacing: 8

        ColumnLayout {
            Layout.preferredWidth: 100
            spacing: 2

            Text {
                text: root.source
                color: sourceColor
                font.pixelSize: 12
                font.family: "Segoe UI"
                font.bold: true
                Layout.fillWidth: true
            }

            Text {
                text: root.value + " " + root.unit
                color: valueColor
                font.pixelSize: 10
                font.family: "Cascadia Mono"
                Layout.fillWidth: true
                visible: value.length > 0
            }
        }

        ColumnLayout {
            Layout.preferredWidth: 32
            Layout.alignment: Qt.AlignCenter

            Text {
                text: flowArrow
                color: arrowColor
                font.pixelSize: 14
                font.family: "Segoe UI"
                Layout.alignment: Qt.AlignHCenter
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                text: root.target
                color: targetColor
                font.pixelSize: 12
                font.family: "Segoe UI"
                font.bold: true
                Layout.fillWidth: true
            }

            Text {
                text: "→ " + root.target
                color: "#a0aec0"
                font.pixelSize: 10
                font.family: "Segoe UI"
            }
        }

        Rectangle {
            id: statusIndicator
            implicitWidth: 8
            implicitHeight: 8
            radius: 4
            color: indicatorColor
            Layout.alignment: Qt.AlignVCenter
        }
    }

    property string flowArrow: "─────►"

    property color sourceColor: "#93c5fd"
    property color targetColor: "#86efac"
    property color arrowColor: {
        switch(status) {
            case "active": return "#22c55e"
            case "warning": return "#f59e0b"
            case "disabled": return "#4a5568"
            default: return "#a0aec0"
        }
    }

    property color valueColor: {
        switch(status) {
            case "active": return "#22c55e"
            case "warning": return "#f59e0b"
            case "disabled": return "#718096"
            default: return "#a0aec0"
        }
    }

    property color indicatorColor: {
        switch(status) {
            case "active": return "#22c55e"
            case "warning": return "#f59e0b"
            case "disabled": return "#6b7280"
            default: return "#a0aec0"
        }
    }
}