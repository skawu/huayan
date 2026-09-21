pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.Online 1.0

/// @brief 在线模式 MQTT 连接配置面板。
///
/// 提供 broker URI 输入、连接/断开操作、状态指示、自动重连开关。
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    property color panelColor: tokens.pageSurfaceDeep
    property color borderColor: tokens.pageSurfacePanelRaised
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color accentColor: tokens.pageAccentStrong
    property color dangerColor: tokens.pageDanger
    property color warningColor: tokens.colorWarning
    property string headingFontFamily: "Segoe UI"
    property string monoFontFamily: "Consolas"
    property int labelWidth: 100

    color: panelColor
    radius: 8
    border.width: 1
    border.color: borderColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        // ── 标题 ──
        Text {
            text: "MQTT Broker 连接"
            color: inkColor
            font.pixelSize: 15
            font.bold: true
            font.family: root.headingFontFamily
        }

        // ── Broker URI ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "Broker URI"
                color: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                Layout.preferredWidth: root.labelWidth
                verticalAlignment: Text.AlignVCenter
            }

            TextField {
                id: brokerUriInput
                Layout.fillWidth: true
                implicitHeight: 32
                placeholderText: "tcp://localhost:1883"
                text: MqttConnectionManager.brokerUri
                color: inkColor
                placeholderTextColor: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                background: Rectangle {
                    color: tokens.pageSurfaceDeep
                    radius: 4
                    border.width: 1
                    border.color: brokerUriInput.activeFocus ? root.accentColor : root.borderColor
                }
                onEditingFinished: {
                    MqttConnectionManager.brokerUri = text
                }
            }
        }

        // ── 连接状态 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "状态"
                color: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                Layout.preferredWidth: root.labelWidth
                verticalAlignment: Text.AlignVCenter
            }

            Rectangle {
                id: statusIndicator
                Layout.preferredWidth: 10
                Layout.preferredHeight: 10
                radius: 5
                color: {
                    switch (MqttConnectionManager.connectionState) {
                    case 2: return root.accentColor   // Connected
                    case 1: return root.warningColor   // Connecting
                    default: return root.dangerColor   // Disconnected
                    }
                }
            }

            Text {
                text: {
                    switch (MqttConnectionManager.connectionState) {
                    case 2: return "已连接"
                    case 1: return "连接中..."
                    default: return "未连接"
                    }
                }
                color: {
                    switch (MqttConnectionManager.connectionState) {
                    case 2: return root.accentColor
                    case 1: return root.warningColor
                    default: return root.dangerColor
                    }
                }
                font.pixelSize: 12
                font.family: root.monoFontFamily
            }

            Item { Layout.fillWidth: true }

            // ── 连接/断开按钮 ──
            Button {
                id: connectBtn
                text: MqttConnectionManager.connectionState === 2 ? "断开" : "连接"
                implicitHeight: 30
                implicitWidth: 80
                enabled: MqttConnectionManager.connectionState !== 1

                contentItem: Text {
                    text: connectBtn.text
                    color: connectBtn.enabled ? tokens.pageTextPrimary : tokens.pageTextNeutral
                    font.pixelSize: 12
                    font.family: root.headingFontFamily
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    color: {
                        if (!connectBtn.enabled) return tokens.pageSurfaceRaised
                        if (MqttConnectionManager.connectionState === 2) return tokens.pageSurfaceAlarmDeep
                        return root.accentColor
                    }
                    radius: 4
                }

                onClicked: {
                    if (MqttConnectionManager.connectionState === 2) {
                        MqttConnectionManager.disconnectFromBroker()
                    } else {
                        MqttConnectionManager.connectToBroker()
                    }
                }
            }
        }

        // ── 自动重连 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "自动重连"
                color: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                Layout.preferredWidth: root.labelWidth
                verticalAlignment: Text.AlignVCenter
            }

            Switch {
                checked: MqttConnectionManager.autoReconnect
                onCheckedChanged: {
                    MqttConnectionManager.autoReconnect = checked
                }
            }

            Item { Layout.fillWidth: true }
        }

        // ── 测试可达性 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Item { Layout.preferredWidth: root.labelWidth }

            Button {
                id: testBtn
                text: "测试连接"
                implicitHeight: 30
                implicitWidth: 120

                contentItem: Text {
                    text: testBtn.text
                    color: tokens.pageTextPrimary
                    font.pixelSize: 12
                    font.family: root.headingFontFamily
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    color: tokens.pageSurfacePanelRaised
                    radius: 4
                }

                onClicked: {
                    MqttConnectionManager.testBrokerReachability(
                        brokerUriInput.text.length > 0 ? brokerUriInput.text : "tcp://localhost:1883"
                    )
                }
            }

            Connections {
                target: MqttConnectionManager
                function onReachabilityTestComplete(reachable: bool, uri: string) {
                    testResult.text = reachable ? "✅ 可达" : "❌ 不可达"
                    testResult.color = reachable ? root.accentColor : root.dangerColor
                }
            }

            Text {
                id: testResult
                text: ""
                font.pixelSize: 12
                font.family: root.monoFontFamily
                verticalAlignment: Text.AlignVCenter
            }
        }

        // ── Client ID ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "Client ID"
                color: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                Layout.preferredWidth: root.labelWidth
                verticalAlignment: Text.AlignVCenter
            }

            TextField {
                id: clientIdInput
                Layout.fillWidth: true
                implicitHeight: 32
                text: MqttConnectionManager.clientId
                color: inkColor
                placeholderText: MqttConnectionManager.clientId
                placeholderTextColor: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                background: Rectangle {
                    color: tokens.pageSurfaceDeep
                    radius: 4
                    border.width: 1
                    border.color: clientIdInput.activeFocus ? root.accentColor : root.borderColor
                }
                onEditingFinished: {
                    MqttConnectionManager.clientId = text
                }
            }
        }

        Item { Layout.fillHeight: true }

        // ── 错误信息 ──
        Text {
            id: errorText
            Layout.fillWidth: true
            text: MqttConnectionManager.lastError
            visible: text.length > 0
            color: root.dangerColor
            font.pixelSize: 11
            font.family: root.monoFontFamily
            wrapMode: Text.WordWrap
        }
    }
}
