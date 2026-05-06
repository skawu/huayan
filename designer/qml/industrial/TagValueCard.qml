Rectangle {
    id: root

    property string tagName: ""
    property string value: "0"
    property string unit: ""
    property string status: "normal"
    property string label: ""

    implicitWidth: 160
    implicitHeight: 100

    color: backgroundColor
    radius: 8
    border.width: 1
    border.color: borderColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.fillWidth: true

            Text {
                text: root.tagName
                color: titleColor
                font.pixelSize: 12
                font.family: "Segoe UI"
                font.bold: true
                Layout.fillWidth: true
            }

            StatusBadge {
                status: root.status
                text: statusText
                visible: status !== "normal"
            }
        }

        Text {
            text: root.label
            color: labelColor
            font.pixelSize: 10
            font.family: "Segoe UI"
            Layout.fillWidth: true
            visible: label.length > 0
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignBottom

            Text {
                id: valueText
                text: root.value
                color: valueColor
                font.pixelSize: 24
                font.family: "Cascadia Mono"
                font.bold: true
                Layout.fillWidth: true
            }

            Text {
                text: root.unit
                color: unitColor
                font.pixelSize: 14
                font.family: "Segoe UI"
                Layout.alignment: Qt.AlignBottom
            }
        }
    }

    property string statusText: {
        switch(status) {
            case "active": return "LIVE"
            case "warning": return "WARN"
            case "error": return "ALARM"
            case "disabled": return "OFF"
            default: return ""
        }
    }

    property color backgroundColor: "#1a202c"
    property color borderColor: {
        switch(status) {
            case "active": return "#38a169"
            case "warning": return "#ed8936"
            case "error": return "#f56565"
            case "disabled": return "#4a5568"
            default: return "#2d3748"
        }
    }

    property color titleColor: "#e2e8f0"
    property color labelColor: "#a0aec0"
    property color valueColor: {
        switch(status) {
            case "active": return "#68d391"
            case "warning": return "#fbd38d"
            case "error": return "#fc8181"
            case "disabled": return "#718096"
            default: return "#e2e8f0"
        }
    }

    property color unitColor: "#a0aec0"
}