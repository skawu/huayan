pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

import "../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    width: 300
    Layout.fillHeight: true
    color: HyTokens.surfacePanel
    border.width: 1
    border.color: HyTokens.borderSubtle

    property int currentTab: 0

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TabBar {
            id: tabBar
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            background: Rectangle {
                color: HyTokens.surfacePanelAlt
                border.width: 0
            }
            currentIndex: root.currentTab
            onCurrentIndexChanged: root.currentTab = currentIndex

            TabButton {
                id: propertiesTab
                text: "属性"
                font.pixelSize: 12
                font.family: HyTokens.fontFamily
                background: Rectangle {
                    color: tabBar.currentIndex === 0 ? HyTokens.surfacePanel : "transparent"
                }
                contentItem: Text {
                    text: propertiesTab.text
                    color: HyTokens.textPrimary
                    font: propertiesTab.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                id: eventsTab
                text: "事件"
                font.pixelSize: 12
                font.family: HyTokens.fontFamily
                background: Rectangle {
                    color: tabBar.currentIndex === 1 ? HyTokens.surfacePanel : "transparent"
                }
                contentItem: Text {
                    text: eventsTab.text
                    color: HyTokens.textPrimary
                    font: eventsTab.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                id: styleTab
                text: "样式"
                font.pixelSize: 12
                font.family: HyTokens.fontFamily
                background: Rectangle {
                    color: tabBar.currentIndex === 2 ? HyTokens.surfacePanel : "transparent"
                }
                contentItem: Text {
                    text: styleTab.text
                    color: HyTokens.textPrimary
                    font: styleTab.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: HyTokens.spaceMd
            currentIndex: root.currentTab

            // --- 属性 Tab ---
            ColumnLayout {
                spacing: HyTokens.spaceSm

                GroupLabel { text: "位置" }
                PropRow { label: "X"; value: "120" }
                PropRow { label: "Y"; value: "84" }

                GroupLabel { text: "尺寸" }
                PropRow { label: "宽度"; value: "240" }
                PropRow { label: "高度"; value: "160" }

                GroupLabel { text: "外观" }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 28
                    Label {
                        text: "背景色"
                        color: HyTokens.textSecondary
                        font.pixelSize: 12
                        Layout.preferredWidth: 70
                        font.family: HyTokens.fontFamily
                    }
                    Rectangle {
                        Layout.preferredWidth: 20
                        Layout.preferredHeight: 20
                        radius: 3
                        border.width: 1
                        border.color: HyTokens.borderSubtle
                        color: tokens.pageTextDim
                    }
                    Label {
                        text: tokens.pageTextDim
                        color: HyTokens.textPrimary
                        font.pixelSize: 12
                        font.family: HyTokens.fontCodeFamily
                    }
                }

                PropRow { label: "边框宽"; value: "2" }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 28
                    Label {
                        text: "边框色"
                        color: HyTokens.textSecondary
                        font.pixelSize: 12
                        Layout.preferredWidth: 70
                        font.family: HyTokens.fontFamily
                    }
                    Rectangle {
                        Layout.preferredWidth: 20
                        Layout.preferredHeight: 20
                        radius: 3
                        border.width: 1
                        border.color: HyTokens.borderSubtle
                        color: tokens.pageAccentPrimary
                    }
                    Label {
                        text: tokens.pageAccentPrimary
                        color: HyTokens.textPrimary
                        font.pixelSize: 12
                        font.family: HyTokens.fontCodeFamily
                    }
                }

                GroupLabel { text: "透明度" }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 28
                    Slider {
                        id: opacitySlider
                        Layout.fillWidth: true
                        from: 0
                        to: 100
                        value: 100
                        stepSize: 1
                        enabled: false
                    }
                    Label {
                        text: Math.round(opacitySlider.value) + "%"
                        color: HyTokens.textPrimary
                        font.pixelSize: 12
                        font.family: HyTokens.fontCodeFamily
                        Layout.preferredWidth: 36
                    }
                }

                Item { Layout.fillHeight: true }
            }

            // --- 事件 Tab ---
            ColumnLayout {
                spacing: HyTokens.spaceSm

                EventPlaceholder { eventName: "onClick"; hint: "点击时触发" }
                EventPlaceholder { eventName: "onValueChanged"; hint: "值变化时触发" }
                EventPlaceholder { eventName: "onVisibleChanged"; hint: "可见性变化时触发" }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 80
                    radius: HyTokens.radiusMd
                    color: HyTokens.surfacePanelAlt
                    border.width: 1
                    border.color: HyTokens.borderSubtle
                    Text {
                        anchors.fill: parent
                        anchors.margins: HyTokens.spaceMd
                        text: "事件绑定为预览占位\n实际绑定在 Designer 中\n通过绑定面板完成"
                        color: HyTokens.textSecondary
                        font.pixelSize: 12
                        font.family: HyTokens.fontFamily
                        wrapMode: Text.WordWrap
                    }
                }

                Item { Layout.fillHeight: true }
            }

            // --- 样式 Tab ---
            ColumnLayout {
                spacing: HyTokens.spaceSm

                GroupLabel { text: "字体" }
                PropRow { label: "字体"; value: "Segoe UI" }
                PropRow { label: "字号"; value: "14" }

                GroupLabel { text: "文本" }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 28
                    Label {
                        text: "颜色"
                        color: HyTokens.textSecondary
                        font.pixelSize: 12
                        Layout.preferredWidth: 70
                        font.family: HyTokens.fontFamily
                    }
                    Rectangle {
                        Layout.preferredWidth: 20
                        Layout.preferredHeight: 20
                        radius: 3
                        border.width: 1
                        border.color: HyTokens.borderSubtle
                        color: tokens.pageTextPrimary
                    }
                    Label {
                        text: tokens.pageTextPrimary
                        color: HyTokens.textPrimary
                        font.pixelSize: 12
                        font.family: HyTokens.fontCodeFamily
                    }
                }
                PropRow { label: "对齐"; value: "左对齐" }

                GroupLabel { text: "间距" }
                PropRow { label: "内边距"; value: "12" }
                PropRow { label: "外边距"; value: "8" }

                Item { Layout.fillHeight: true }
            }
        }
    }

    component GroupLabel: Label {
        Layout.fillWidth: true
        Layout.topMargin: HyTokens.spaceSm
        color: HyTokens.brandPrimaryHover
        font.pixelSize: 11
        font.bold: true
        font.family: HyTokens.fontFamily
    }

    component PropRow: Rectangle {
        property string label: ""
        property string value: ""

        Layout.fillWidth: true
        implicitHeight: 28
        color: "transparent"

        RowLayout {
            anchors.fill: parent
            Label {
                text: label
                color: HyTokens.textSecondary
                font.pixelSize: 12
                Layout.preferredWidth: 70
                font.family: HyTokens.fontFamily
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 24
                radius: HyTokens.radiusSm
                color: HyTokens.surfacePanelAlt
                border.width: 1
                border.color: HyTokens.borderSubtle
                Label {
                    anchors.left: parent.left
                    anchors.leftMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    text: value
                    color: HyTokens.textPrimary
                    font.pixelSize: 12
                    font.family: HyTokens.fontCodeFamily
                }
            }
        }
    }

    component EventPlaceholder: Rectangle {
        property string eventName: ""
        property string hint: ""

        Layout.fillWidth: true
        implicitHeight: 44
        radius: HyTokens.radiusSm
        color: HyTokens.surfacePanelAlt
        border.width: 1
        border.color: HyTokens.borderSubtle

        RowLayout {
            anchors.fill: parent
            anchors.margins: HyTokens.spaceSm
            Label {
                text: eventName
                color: HyTokens.textPrimary
                font.pixelSize: 12
                font.family: HyTokens.fontCodeFamily
                Layout.preferredWidth: 120
            }
            Label {
                text: hint
                color: HyTokens.textSecondary
                font.pixelSize: 11
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
        }
    }
}
