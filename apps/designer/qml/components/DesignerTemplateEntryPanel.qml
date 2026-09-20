pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../apps/common/qml/theme" as SharedTokens

Rectangle {
    id: root

    property var tokens: SharedTokens.HySharedDesignTokens {}
    property var templateModel: null
    property string selectedTemplateKey: ""
    property string selectedTemplateLabel: ""
    property string selectedTemplateDescription: ""
    property string selectedTemplateShortLabel: ""
    property color panelAltColor: tokens.colorBgPanelAlt
    property color panelColor: tokens.colorBgPanel
    property color panelSoftColor: tokens.colorBorderSoft
    property color borderColor: tokens.colorBorder
    property color highlightColor: tokens.colorAccent
    property color inkColor: tokens.colorTextPrimary
    property color mutedInkColor: tokens.colorTextSecondary
    property string headingFontFamily: "Segoe UI"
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
    radius: tokens.radiusMd
    color: root.panelAltColor
    border.width: tokens.borderThin
    border.color: root.borderColor

    component ActionButton: Button {
        id: actionButton
        implicitHeight: 34
        implicitWidth: 92
        padding: 0

        contentItem: Text {
            text: actionButton.text
            color: actionButton.enabled ? root.inkColor : root.mutedInkColor
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: tokens.fontSm
            font.family: root.bodyFontFamily
            font.bold: true
        }

        background: Rectangle {
            radius: tokens.radiusMd
            color: actionButton.hovered ? Qt.lighter(root.panelSoftColor, 1.05) : root.panelColor
            border.width: tokens.borderThin
            border.color: actionButton.enabled ? root.borderColor : tokens.shadowColorBase
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: tokens.spaceSm
        spacing: tokens.spaceXs

        Text {
            text: "从模板创建页面"
            color: root.inkColor
            font.pixelSize: tokens.fontSm
            font.bold: true
            font.family: root.headingFontFamily
        }

        Text {
            text: root.selectedTemplateLabel + "  |  " + root.selectedTemplateDescription
            color: root.mutedInkColor
            font.pixelSize: tokens.fontXs
            wrapMode: Text.WordWrap
            font.family: root.bodyFontFamily
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: tokens.spaceXs

            Repeater {
                model: root.templateModel

                delegate: Rectangle {
                    id: templateChip
                    required property string key
                    required property string shortLabel

                    Layout.fillWidth: true
                    implicitHeight: 28
                    radius: tokens.radiusSm
                    color: root.selectedTemplateKey === key ? root.panelSoftColor : root.panelColor
                    border.width: tokens.borderThin
                    border.color: root.selectedTemplateKey === key ? root.highlightColor : root.borderColor

                    Text {
                        anchors.centerIn: parent
                        text: templateChip.shortLabel
                        color: root.selectedTemplateKey === templateChip.key ? root.inkColor : root.mutedInkColor
                        font.pixelSize: tokens.fontXs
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
