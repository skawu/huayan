Rectangle {
    id: root

    property string currentItem: ""
    property int iconSize: 20
    property int itemHeight: 48

    implicitWidth: 64
    color: backgroundColor
    border.width: 1
    border.color: borderColor

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 12
        anchors.bottomMargin: 12
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: itemHeight

            Rectangle {
                id: logoArea
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 8
                color: logoColor

                Text {
                    anchors.centerIn: parent
                    text: "HY"
                    color: "#ffffff"
                    font.pixelSize: 14
                    font.family: "Segoe UI"
                    font.bold: true
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 12
        }

        ColumnLayout {
            id: navItems
            Layout.fillWidth: true
            spacing: 2
        }

        Item {
            Layout.fillHeight: true
        }

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 12
        }

        Rectangle {
            id: bottomIndicator
            Layout.fillWidth: true
            Layout.preferredHeight: 4
            radius: 2
            color: accentColor
        }
    }

    function addNavItem(id, icon, label) {
        var item = navItem.createObject(navItems)
        item.itemId = id
        item.iconText = icon
        item.labelText = label
        item.isSelected = (id === root.currentItem)
        item.onClicked.connect(function() {
            root.currentItem = id
            root.navigated(id)
        })
        return item
    }

    function setCurrentItem(id) {
        currentItem = id
        var items = navItems.children
        for (var i = 0; i < items.length; i++) {
            items[i].isSelected = (items[i].itemId === id)
        }
    }

    signal navigated(string id)

    property color backgroundColor: "#0d1117"
    property color borderColor: "#21262d"
    property color logoColor: "#238636"
    property color accentColor: "#388bfd"

    Component {
        id: navItem

        Rectangle {
            property string itemId: ""
            property string iconText: ""
            property string labelText: ""
            property bool isSelected: false

            Layout.fillWidth: true
            Layout.preferredHeight: itemHeight
            radius: 8
            color: isSelected ? selectedColor : "transparent"
            border.width: isSelected ? 1 : 0
            border.color: accentColor

            RowLayout {
                anchors.fill: parent
                anchors.margins: 8

                Text {
                    text: iconText
                    color: isSelected ? selectedIconColor : iconColor
                    font.pixelSize: iconSize
                    Layout.alignment: Qt.AlignCenter
                }
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true

                onEntered: {
                    if (!isSelected) parent.color = hoverColor
                }
                onExited: {
                    if (!isSelected) parent.color = "transparent"
                }

                onClicked: parent.clicked()
            }

            signal clicked()

            property color selectedColor: "#1f6feb"
            property color hoverColor: "#21262d"
            property color iconColor: "#8b949e"
            property color selectedIconColor: "#ffffff"
        }
    }
}