Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    property color borderColor: "#2d3748"
    property color backgroundColor: "#1a202c"
    property color hoverBackgroundColor: "#1e3a5f"
    property color pressedBackgroundColor: "#2c4a6f"
    property color titleColor: "#e2e8f0"
    property color subtitleColor: "#a0aec0"
    property int cornerRadius: 8
    property int padding: 12
    property bool interactive: true
    property bool elevated: false

    signal clicked()
    signal hovered(bool hovered)

    color: isPressed ? pressedBackgroundColor : (isHovered ? hoverBackgroundColor : backgroundColor)
    radius: cornerRadius
    border.width: 1
    border.color: isHovered ? "#4299e1" : borderColor
    elevation: elevated ? 4 : 0

    state: "normal"
    states: [
        State {
            name: "hover"
            PropertyChanges { target: root; border.color: "#4299e1" }
        },
        State {
            name: "pressed"
            PropertyChanges { target: root; color: pressedBackgroundColor }
        },
        State {
            name: "warning"
            PropertyChanges { target: root; border.color: "#ed8936" }
        },
        State {
            name: "error"
            PropertyChanges { target: root; border.color: "#f56565" }
        }
    ]

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: padding

        Text {
            id: titleText
            text: root.title
            color: titleColor
            font.pixelSize: 14
            font.bold: true
            font.family: "Segoe UI"
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
        }

        Text {
            id: subtitleText
            text: root.subtitle
            color: subtitleColor
            font.pixelSize: 11
            font.family: "Segoe UI"
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            visible: subtitle.length > 0
        }

        Item {
            Layout.fillHeight: true
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        enabled: interactive
        hoverEnabled: interactive

        property bool isHovered: false
        property bool isPressed: false

        onHoveredChanged: {
            root.hovered(hovered)
            if (hovered) {
                root.state = "hover"
            } else if (!mouseArea.isPressed) {
                root.state = "normal"
            }
        }

        onPressedChanged: {
            mouseArea.isPressed = pressed
            if (pressed) {
                root.state = "pressed"
            } else {
                root.state = mouseArea.isHovered ? "hover" : "normal"
            }
        }

        onClicked: root.clicked()
    }
}