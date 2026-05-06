Rectangle {
    id: root

    property string status: "normal"
    property string text: ""
    property int cornerRadius: 4
    property int paddingHorizontal: 8
    property int paddingVertical: 4

    implicitWidth: Math.max(60, statusText.implicitWidth + paddingHorizontal * 2)
    implicitHeight: statusText.implicitHeight + paddingVertical * 2

    radius: cornerRadius

    color: statusColor
    border.width: 1
    border.color: statusBorderColor

    RowLayout {
        anchors.fill: parent
        anchors.margins: paddingHorizontal

        Rectangle {
            id: statusDot
            implicitWidth: 6
            implicitHeight: 6
            radius: 3
            color: statusDotColor
            Layout.alignment: Qt.AlignVCenter
            Layout.rightMargin: 6
        }

        Text {
            id: statusText
            text: root.text
            color: textColor
            font.pixelSize: 11
            font.family: "Segoe UI"
            font.bold: true
            Layout.alignment: Qt.AlignVCenter
        }
    }

    property color statusColor: {
        switch(status) {
            case "active": return "#1a365d"
            case "warning": return "#4a2c0a"
            case "error": return "#4a1a1a"
            case "disabled": return "#2d3748"
            default: return "#2d3748"
        }
    }

    property color statusBorderColor: {
        switch(status) {
            case "active": return "#3182ce"
            case "warning": return "#ed8936"
            case "error": return "#f56565"
            case "disabled": return "#4a5568"
            default: return "#4a5568"
        }
    }

    property color statusDotColor: {
        switch(status) {
            case "active": return "#38a169"
            case "warning": return "#ed8936"
            case "error": return "#f56565"
            case "disabled": return "#718096"
            default: return "#a0aec0"
        }
    }

    property color textColor: {
        switch(status) {
            case "active": return "#90cdf4"
            case "warning": return "#fbd38d"
            case "error": return "#fc8181"
            case "disabled": return "#a0aec0"
            default: return "#e2e8f0"
        }
    }
}