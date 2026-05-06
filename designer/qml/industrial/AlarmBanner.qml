Rectangle {
    id: root

    property string level: "warning"
    property string message: ""
    property string timestamp: ""
    property bool autoHide: false
    property int autoHideDelay: 5000
    property bool dismissible: true

    signal dismissed()

    implicitHeight: 56
    color: bannerColor
    border.width: 1
    border.color: borderColor

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        Rectangle {
            id: levelIndicator
            implicitWidth: 4
            implicitHeight: 32
            radius: 2
            color: indicatorColor
            Layout.alignment: Qt.AlignVCenter
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                text: root.message
                color: textColor
                font.pixelSize: 13
                font.family: "Segoe UI"
                font.bold: true
                Layout.fillWidth: true
            }

            Text {
                text: root.timestamp
                color: secondaryTextColor
                font.pixelSize: 11
                font.family: "Segoe UI"
                Layout.fillWidth: true
                visible: timestamp.length > 0
            }
        }

        Item {
            Layout.fillWidth: true
        }

        Rectangle {
            id: dismissButton
            implicitWidth: 28
            implicitHeight: 28
            radius: 4
            color: hoverColor
            visible: dismissible

            Text {
                anchors.centerIn: parent
                text: "×"
                color: textColor
                font.pixelSize: 16
                font.bold: true
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true

                onEntered: dismissButton.color = hoverColor
                onExited: dismissButton.color = "transparent"

                onClicked: {
                    root.dismissed()
                    root.visible = false
                }
            }
        }
    }

    property color bannerColor: {
        switch(level) {
            case "error": return "#2d1a1a"
            case "warning": return "#2d231a"
            case "info": return "#1a2d3d"
            default: return "#2d2d2d"
        }
    }

    property color borderColor: {
        switch(level) {
            case "error": return "#f56565"
            case "warning": return "#ed8936"
            case "info": return "#4299e1"
            default: return "#a0aec0"
        }
    }

    property color indicatorColor: {
        switch(level) {
            case "error": return "#f56565"
            case "warning": return "#ed8936"
            case "info": return "#4299e1"
            default: return "#a0aec0"
        }
    }

    property color textColor: {
        switch(level) {
            case "error": return "#fc8181"
            case "warning": return "#fbd38d"
            case "info": return "#90cdf4"
            default: return "#e2e8f0"
        }
    }

    property color secondaryTextColor: "#a0aec0"
    property color hoverColor: "rgba(255,255,255,0.1)"

    Timer {
        id: autoHideTimer
        interval: autoHideDelay
        running: autoHide && visible
        repeat: false

        onTriggered: {
            root.dismissed()
            root.visible = false
        }
    }
}