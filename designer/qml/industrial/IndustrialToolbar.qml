Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""

    implicitHeight: 56
    color: backgroundColor
    border.width: 1
    border.color: borderColor

    RowLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 12

        Item {
            Layout.preferredWidth: 24
            Layout.fillHeight: true
        }

        ColumnLayout {
            spacing: 0

            Text {
                text: root.title
                color: titleColor
                font.pixelSize: 14
                font.family: "Segoe UI"
                font.bold: true
            }

            Text {
                text: root.subtitle
                color: subtitleColor
                font.pixelSize: 11
                font.family: "Segoe UI"
                visible: subtitle.length > 0
            }
        }

        Item {
            Layout.fillWidth: true
        }

        RowLayout {
            id: actionsRow
            spacing: 4
            Layout.alignment: Qt.AlignVCenter
        }

        Item {
            Layout.preferredWidth: 8
        }
    }

    function addAction(text, icon, onClick) {
        var action = actionButton.createObject(actionsRow)
        action.text = text
        action.iconText = icon
        action.onClicked.connect(onClick)
        return action
    }

    property color backgroundColor: "#1a202c"
    property color borderColor: "#2d3748"
    property color titleColor: "#e2e8f0"
    property color subtitleColor: "#a0aec0"

    Component {
        id: actionButton

        Rectangle {
            property string text: ""
            property string iconText: ""
            property color hoverColor: "#2d3748"
            property color pressedColor: "#4a5568"

            implicitWidth: Math.max(48, actionText.implicitWidth + 16)
            implicitHeight: 36
            radius: 6
            color: "transparent"

            RowLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 4
                Layout.alignment: Qt.AlignCenter

                Text {
                    text: iconText
                    color: "#e2e8f0"
                    font.pixelSize: 14
                }

                Text {
                    id: actionText
                    text: parent.text
                    color: "#e2e8f0"
                    font.pixelSize: 12
                    font.family: "Segoe UI"
                    visible: text.length > 0
                }
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true

                onEntered: parent.color = hoverColor
                onExited: parent.color = "transparent"

                onPressed: parent.color = pressedColor
                onReleased: parent.color = hoverColor

                onClicked: parent.clicked()
            }

            signal clicked()
        }
    }
}