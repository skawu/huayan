pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    required property color pageColor
    required property color themeSoftLine
    required property real designWidth
    required property real designHeight
    required property real stageScale
    required property bool showingValidationLayout
    required property Component validationTemplate
    required property var themeObject
    property alias stageHost: stage

    Item {
        id: stage
        width: root.designWidth
        height: root.designHeight
        scale: root.stageScale
        transformOrigin: Item.TopLeft

        Rectangle {
            anchors.fill: parent
            color: root.pageColor
        }

        Repeater {
            model: 16

            Rectangle {
                required property int index
                x: index * (stage.width / 16)
                y: 0
                width: 1
                height: stage.height
                color: root.themeSoftLine
                opacity: 0.28
            }
        }

        Repeater {
            model: 8

            Rectangle {
                required property int index
                x: 0
                y: index * (stage.height / 8)
                width: stage.width
                height: 1
                color: root.themeSoftLine
                opacity: 0.24
            }
        }

        Loader {
            id: validationTemplateLoader
            anchors.fill: parent
            active: root.showingValidationLayout
            visible: root.showingValidationLayout
            sourceComponent: active ? root.validationTemplate : null

            onLoaded: {
                if (item) {
                    item.theme = root.themeObject
                }
            }
        }
    }
}
