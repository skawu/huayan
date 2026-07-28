pragma ComponentBehavior: Bound

import QtQuick
import "../qml/components/common" as CommonComponents
import "../qml/components/process" as ProcessComponents

Item {
    id: chuteDecorRoot

            Rectangle {
                x: 1014
                y: 112
                width: 126
                height: 146
                radius: 18
                color: "#0e1f2d"
                border.width: 1
                border.color: theme.themeAccent

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 14
                    width: 102
                    height: 74
                    source: "qrc:/assets/primitives/process/proc_flow_arrow.svg"
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 30
                    text: "Transfer"
                    color: theme.themeText
                    font.pixelSize: 15
                    font.bold: true
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 14
                    text: "A/B split"
                    color: theme.themeMuted
                    font.pixelSize: 11
                }
            }

            Rectangle {
                x: 1006
                y: 118
                width: 18
                height: 154
                radius: 9
                color: "#0e2232"
                border.width: 1
                border.color: theme.themeAccent
                opacity: 0.74
            }

            Rectangle {
                x: 1136
                y: 164
                width: 40
                height: 20
                radius: 8
                color: "#17384c"
                border.width: 1
                border.color: theme.themeWarning
                opacity: 0.88
            }

            Rectangle {
                x: 1150
                y: 190
                width: 82
                height: 12
                radius: 6
                color: "#18384c"
                border.width: 1
                border.color: theme.themeLine
                opacity: 0.92
            }

            Rectangle {
                x: 994
                y: 104
                width: 164
                height: 168
                radius: 22
                color: "#0a1823"
                border.width: 1
                border.color: "#204766"
                opacity: 0.3
            }
}
