pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    width: 300
    Layout.fillHeight: true
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    property int currentTab: 0

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TabBar {
            id: tabBar
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            background: Rectangle {
                color: HyPrototypeTheme.panelAlt
                border.width: 0
            }
            currentIndex: root.currentTab
            onCurrentIndexChanged: root.currentTab = currentIndex

            TabButton {
                text: "属性"
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
                background: Rectangle {
                    color: tabBar.currentIndex === 0 ? HyPrototypeTheme.panel : "transparent"
                }
                contentItem: Text {
                    text: parent.text
                    color: HyPrototypeTheme.ink
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                text: "事件"
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
                background: Rectangle {
                    color: tabBar.currentIndex === 1 ? HyPrototypeTheme.panel : "transparent"
                }
                contentItem: Text {
                    text: parent.text
                    color: HyPrototypeTheme.ink
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
            TabButton {
                text: "样式"
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
                background: Rectangle {
                    color: tabBar.currentIndex === 2 ? HyPrototypeTheme.panel : "transparent"
                }
                contentItem: Text {
                    text: parent.text
                    color: HyPrototypeTheme.ink
                    font: parent.font
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: HyPrototypeTheme.marginPage
            currentIndex: root.currentTab

            // --- 属性 Tab ---
            ColumnLayout {
                spacing: HyPrototypeTheme.spacingSm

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
                        color: HyPrototypeTheme.muted
                        font.pixelSize: 12
                        Layout.preferredWidth: 70
                        font.family: HyPrototypeTheme.bodyFont
                    }
                    Rectangle {
                        Layout.preferredWidth: 20
                        Layout.preferredHeight: 20
                        radius: 3
                        border.width: 1
                        border.color: HyPrototypeTheme.border
                        color: tokens.pageTextDim
                    }
                    Label {
                        text: tokens.pageTextDim
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.monoFont
                    }
                }

                PropRow { label: "边框宽"; value: "2" }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 28
                    Label {
                        text: "边框色"
                        color: HyPrototypeTheme.muted
                        font.pixelSize: 12
                        Layout.preferredWidth: 70
                        font.family: HyPrototypeTheme.bodyFont
                    }
                    Rectangle {
                        Layout.preferredWidth: 20
                        Layout.preferredHeight: 20
                        radius: 3
                        border.width: 1
                        border.color: HyPrototypeTheme.border
                        color: tokens.pageAccentPrimary
                    }
                    Label {
                        text: tokens.pageAccentPrimary
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.monoFont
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
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.monoFont
                        Layout.preferredWidth: 36
                    }
                }

                Item { Layout.fillHeight: true }
            }

            // --- 事件 Tab ---
            ColumnLayout {
                spacing: HyPrototypeTheme.spacingSm

                EventPlaceholder { eventName: "onClick"; hint: "点击时触发" }
                EventPlaceholder { eventName: "onValueChanged"; hint: "值变化时触发" }
                EventPlaceholder { eventName: "onVisibleChanged"; hint: "可见性变化时触发" }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 80
                    radius: HyPrototypeTheme.radiusMd
                    color: HyPrototypeTheme.panelAlt
                    border.width: 1
                    border.color: HyPrototypeTheme.border
                    Text {
                        anchors.fill: parent
                        anchors.margins: HyPrototypeTheme.marginPage
                        text: "事件绑定为预览占位\n实际绑定在 Designer 中\n通过绑定面板完成"
                        color: HyPrototypeTheme.muted
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.bodyFont
                        wrapMode: Text.WordWrap
                    }
                }

                Item { Layout.fillHeight: true }
            }

            // --- 样式 Tab ---
            ColumnLayout {
                spacing: HyPrototypeTheme.spacingSm

                GroupLabel { text: "字体" }
                PropRow { label: "字体"; value: "Segoe UI" }
                PropRow { label: "字号"; value: "14" }

                GroupLabel { text: "文本" }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 28
                    Label {
                        text: "颜色"
                        color: HyPrototypeTheme.muted
                        font.pixelSize: 12
                        Layout.preferredWidth: 70
                        font.family: HyPrototypeTheme.bodyFont
                    }
                    Rectangle {
                        Layout.preferredWidth: 20
                        Layout.preferredHeight: 20
                        radius: 3
                        border.width: 1
                        border.color: HyPrototypeTheme.border
                        color: tokens.pageTextPrimary
                    }
                    Label {
                        text: tokens.pageTextPrimary
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.monoFont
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
        Layout.topMargin: HyPrototypeTheme.spacingSm
        text: parent.text
        color: HyPrototypeTheme.highlight
        font.pixelSize: 11
        font.bold: true
        font.family: HyPrototypeTheme.headingFont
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
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                Layout.preferredWidth: 70
                font.family: HyPrototypeTheme.bodyFont
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 24
                radius: HyPrototypeTheme.radiusSm
                color: HyPrototypeTheme.panelAlt
                border.width: 1
                border.color: HyPrototypeTheme.border
                Label {
                    anchors.left: parent.left
                    anchors.leftMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    text: value
                    color: HyPrototypeTheme.ink
                    font.pixelSize: 12
                    font.family: HyPrototypeTheme.monoFont
                }
            }
        }
    }

    component EventPlaceholder: Rectangle {
        property string eventName: ""
        property string hint: ""

        Layout.fillWidth: true
        implicitHeight: 44
        radius: HyPrototypeTheme.radiusSm
        color: HyPrototypeTheme.panelAlt
        border.width: 1
        border.color: HyPrototypeTheme.border

        RowLayout {
            anchors.fill: parent
            anchors.margins: HyPrototypeTheme.spacingSm
            Label {
                text: eventName
                color: HyPrototypeTheme.ink
                font.pixelSize: 12
                font.family: HyPrototypeTheme.monoFont
                Layout.preferredWidth: 120
            }
            Label {
                text: hint
                color: HyPrototypeTheme.muted
                font.pixelSize: 11
                font.family: HyPrototypeTheme.bodyFont
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
        }
    }
}
