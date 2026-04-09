pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property var templateModel: null
    property string selectedTemplateKey: ""
    property string selectedTemplateLabel: ""
    property string selectedTemplateDescription: ""
    property string selectedTemplateShortLabel: ""
    property color panelAltColor: "#132332"
    property color panelColor: "#102637"
    property color panelSoftColor: "#153a54"
    property color borderColor: "#214767"
    property color highlightColor: "#2dc6ff"
    property color inkColor: "#dbe8f2"
    property color mutedInkColor: "#7e97ac"
    property string headingFontFamily: "Bahnschrift"
    property string bodyFontFamily: "Segoe UI"

    signal selectedTemplateKeyChangedByUser(string templateKey)
    signal createTemplatePageRequested()
    signal buildOverviewStarterRequested()
    signal buildVideoStarterRequested()
    signal buildOverviewAssemblyRequested()
    signal buildVideoAssemblyRequested()
    signal buildProcessStarterRequested()
    signal buildProcessAssemblyRequested()

    Layout.fillWidth: true
    implicitHeight: 134
    radius: 10
    color: panelAltColor
    border.width: 1
    border.color: borderColor

    component ActionButton: Button {
        id: actionButton
        implicitHeight: 34
        implicitWidth: 92
        padding: 0

        contentItem: Text {
            text: actionButton.text
            color: actionButton.enabled ? "#d7e2ef" : "#5e7389"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 12
            font.family: root.bodyFontFamily
            font.bold: true
        }

        background: Rectangle {
            radius: 10
            color: actionButton.hovered ? Qt.lighter(root.panelSoftColor, 1.05) : root.panelColor
            border.width: 1
            border.color: actionButton.enabled ? root.borderColor : "#162634"
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 6

        Text {
            text: "从模板创建页面"
            color: root.inkColor
            font.pixelSize: 12
            font.bold: true
            font.family: root.headingFontFamily
        }

        Text {
            text: root.selectedTemplateLabel + "  |  " + root.selectedTemplateDescription
            color: root.mutedInkColor
            font.pixelSize: 10
            wrapMode: Text.WordWrap
            font.family: root.bodyFontFamily
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            Repeater {
                model: root.templateModel

                delegate: Rectangle {
                    id: templateChip
                    required property string key
                    required property string shortLabel

                    Layout.fillWidth: true
                    implicitHeight: 28
                    radius: 8
                    color: root.selectedTemplateKey === key ? root.panelSoftColor : root.panelColor
                    border.width: 1
                    border.color: root.selectedTemplateKey === key ? root.highlightColor : root.borderColor

                    Text {
                        anchors.centerIn: parent
                        text: templateChip.shortLabel
                        color: root.selectedTemplateKey === templateChip.key ? root.inkColor : root.mutedInkColor
                        font.pixelSize: 10
                        font.bold: root.selectedTemplateKey === templateChip.key
                        font.family: root.bodyFontFamily
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.selectedTemplateKeyChangedByUser(templateChip.key)
                    }
                }
            }
        }

        ActionButton {
            text: "创建 " + root.selectedTemplateShortLabel + " 页面"
            Layout.fillWidth: true
            onClicked: root.createTemplatePageRequested()
        }

        ActionButton {
            visible: root.selectedTemplateKey === "overview-p0"
            text: "在当前页生成总览 P0 起版"
            Layout.fillWidth: true
            onClicked: root.buildOverviewStarterRequested()
        }

        ActionButton {
            visible: root.selectedTemplateKey === "video-p0"
            text: "在当前页生成视频 P0 起版"
            Layout.fillWidth: true
            onClicked: root.buildVideoStarterRequested()
        }

        ActionButton {
            visible: root.selectedTemplateKey === "overview-p0"
            text: "在当前页生成总览 P0 骨架"
            Layout.fillWidth: true
            onClicked: root.buildOverviewAssemblyRequested()
        }

        ActionButton {
            visible: root.selectedTemplateKey === "video-p0"
            text: "在当前页生成视频 P0 骨架"
            Layout.fillWidth: true
            onClicked: root.buildVideoAssemblyRequested()
        }

        ActionButton {
            visible: root.selectedTemplateKey === "process-p0"
            text: "在当前页生成流程 P0 起版"
            Layout.fillWidth: true
            onClicked: root.buildProcessStarterRequested()
        }

        ActionButton {
            visible: root.selectedTemplateKey === "process-p0"
            text: "在当前页生成流程 P0 骨架"
            Layout.fillWidth: true
            onClicked: root.buildProcessAssemblyRequested()
        }
    }
}
