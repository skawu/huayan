pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"
// 批 3（HR-06 D105-b）：`../state/HyStateColors.qml` 为死件（仅 import、零引用）⇒ 已删除并移除导入。

Item {
    id: root

    property var alarms: []
    property int maxVisible: 5
    property bool isFlashing: true
    property bool isAcknowledged: false

    signal acknowledge(int index)
    signal silence(int index)
    signal restore(int index)

    ListView {
        id: listView
        anchors.fill: parent
        clip: true
        model: root.alarms.slice(0, root.maxVisible)
        spacing: 2

        delegate: Rectangle {
            width: listView.width
            height: 32
            radius: HyThemeTokens.radiusSm
            color: {
                if (!modelData.isAcknowledged && modelData.level === "紧急") return HyThemeTokens.stateBgAlarm
                if (modelData.level === "紧急") return HyThemeTokens.stateBgWarn
                return HyThemeTokens.colorBgSurface
            }
            border.width: 1
            border.color: {
                if (!modelData.isAcknowledged && modelData.level === "紧急") return HyThemeTokens.pageDanger
                return HyThemeTokens.colorBorder
            }

            Row {
                anchors.fill: parent
                anchors.margins: 4
                spacing: 8

                Rectangle {
                    width: 8
                    height: 8
                    radius: 4
                    anchors.verticalCenter: parent.verticalCenter
                    color: {
                        if (modelData.level === "紧急") return HyThemeTokens.pageDanger
                        if (modelData.level === "重要") return HyThemeTokens.colorWarning
                        return HyThemeTokens.pageWarningAmber
                    }
                    SequentialAnimation on color {
                        running: !modelData.isAcknowledged && modelData.level === "紧急" && root.isFlashing
                        loops: Animation.Infinite
                        ColorAnimation { to: HyThemeTokens.onAccentText; duration: 250 }
                        ColorAnimation { to: HyThemeTokens.pageDanger; duration: 250 }
                    }
                }

                Text {
                    text: modelData.timestamp || ""
                    font.pixelSize: HyThemeTokens.fontXs
                    color: HyThemeTokens.colorTextSecondary
                    width: 140
                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: "[" + (modelData.level || "") + "]"
                    font.pixelSize: HyThemeTokens.fontXs
                    font.bold: true
                    color: {
                        if (modelData.level === "紧急") return HyThemeTokens.pageDanger
                        if (modelData.level === "重要") return HyThemeTokens.colorWarning
                        return HyThemeTokens.pageWarningAmber
                    }
                    width: 50
                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: modelData.message || ""
                    font.pixelSize: HyThemeTokens.fontSm
                    color: HyThemeTokens.colorTextPrimary
                    elide: Text.ElideRight
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - 240
                }
            }

            MouseArea {
                anchors.fill: parent
                onClicked: {
                    if (!modelData.isAcknowledged)
                        root.acknowledge(index)
                }
            }

            Rectangle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 4
                width: 50
                height: 20
                radius: 3
                color: modelData.isAcknowledged ? HyThemeTokens.colorTextPrimary : HyThemeTokens.colorSuccess
                visible: !modelData.isAcknowledged
                Text {
                    anchors.centerIn: parent
                    text: "确认"
                    font.pixelSize: 10
                    color: "white"
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: root.acknowledge(index)
                }
            }
        }
    }

    Text {
        anchors.centerIn: parent
        text: "暂无告警"
        font.pixelSize: HyThemeTokens.fontSm
        color: HyThemeTokens.colorTextMuted
        visible: root.alarms.length === 0
    }
}