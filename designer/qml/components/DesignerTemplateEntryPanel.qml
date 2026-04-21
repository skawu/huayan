pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../shared/designtokens" as SharedTokens

Rectangle {
    id: root

    property var tokens: SharedTokens.HySharedDesignTokens {}
    property var templateModel: null
    property string selectedTemplateKey: ""
    property string selectedTemplateLabel: ""
    property string selectedTemplateDescription: ""
    property string selectedTemplateShortLabel: ""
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
    radius: tokens.radiusMd
    color: tokens.colorBgPanelAlt
    border.width: tokens.borderThin
    border.color: tokens.colorBorder

    component ActionButton: Button {
        id: actionButton
        implicitHeight: 34
        implicitWidth: 92
        padding: 0

        contentItem: Text {
            text: actionButton.text
            color: actionButton.enabled ? tokens.colorTextPrimary : tokens.colorTextSecondary
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: tokens.fontSm
            font.family: root.bodyFontFamily
            font.bold: true
        }

        background: Rectangle {
            radius: tokens.radiusMd
            color: actionButton.hovered ? Qt.lighter(tokens.colorBorderSoft, 1.05) : tokens.colorBgPanel
            border.width: tokens.borderThin
            border.color: actionButton.enabled ? tokens.colorBorder : "#162634"
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: tokens.spaceSm
        spacing: tokens.spaceXs

        Text {
            text: "从模板创建页面"
            color: root.tokens.colorTextPrimary
            font.pixelSize: tokens.fontSm
            font.bold: true
            font.family: root.headingFontFamily
        }

        Text {
            text: root.selectedTemplateLabel + "  |  " + root.selectedTemplateDescription
            color: root.tokens.colorTextSecondary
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
                    color: root.selectedTemplateKey === key ? root.tokens.colorBorderSoft : root.tokens.colorBgPanel
                    border.width: tokens.borderThin
                    border.color: root.selectedTemplateKey === key ? root.tokens.colorAccent : root.tokens.colorBorder

                    Text {
                        anchors.centerIn: parent
                        text: templateChip.shortLabel
                        color: root.selectedTemplateKey === templateChip.key ? root.tokens.colorTextPrimary : root.tokens.colorTextSecondary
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
