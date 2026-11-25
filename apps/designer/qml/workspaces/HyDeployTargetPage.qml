pragma ComponentBehavior: Bound

// deployTarget 部署目标与发布配置（#1177 第一阶段：目的建设页面）
// 职责：选择部署目标、锁定依赖并配置发布参数（IA 基线任务）。
// 交互：目标选择（本机 Runtime / 边缘网关，含能力说明）→ 依赖锁展示 →
//       发布参数表单（版本/通道/说明）→ 配置摘要。
import QtQuick
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root
    color: HyDesignerPageTheme.bgLight

    property var targets: [
        { id: "local", name: "本机 Runtime", detail: "便携安装 · 单实例 · 适合试用与验收", ready: true },
        { id: "edge", name: "边缘网关", detail: "systemd 服务 · 断网续传 · 需网关凭证", ready: false }
    ]
    property string selectedTarget: "local"
    property string version: "0.1.0"
    property string channel: "internal"
    property string releaseNotes: "参考泵首个垂直切片：MQTT 数据接入 + 泵房监控画面 + 告警规则。"

    readonly property var channels: ["internal", "beta", "stable"]
    readonly property var depLock: [
        { name: "Qt", version: "6.8.3 LTS", state: "locked" },
        { name: "paho.mqtt.c", version: "1.2.0", state: "locked" },
        { name: "open62541", version: "1.3.x", state: "locked" },
        { name: "rapidjson", version: "1.1.0", state: "vendored" }
    ]

    function selectedTargetObj() {
        for (let i = 0; i < targets.length; ++i)
            if (targets[i].id === selectedTarget) return targets[i]
        return null
    }
    function canRelease() {
        const t = selectedTargetObj()
        return t && t.ready && version.trim().length > 0
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyDesignerPageTheme.marginPage + 6
        spacing: HyDesignerPageTheme.spacingMd

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "deployTarget · 部署目标与发布配置"
                    color: HyDesignerPageTheme.textPrimary
                    font.family: HyDesignerPageTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "选择部署目标、锁定依赖并配置发布参数；发布任务在 publish 发起。"
                    color: HyDesignerPageTheme.textSecondary
                    font.family: HyDesignerPageTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: deployBanner.implicitHeight + 16
            radius: HyDesignerPageTheme.radiusMd
            color: HyDesignerPageTheme.bgLight
            border.color: HyDesignerPageTheme.warning
            border.width: 1
            Text {
                id: deployBanner
                anchors.fill: parent
                anchors.margins: 8
                text: "原型演示边界：本页仅采集发布配置（目标 / 依赖锁 / 参数）。真实 Release Baseline / RuntimePackage 构建与发布由持续集成 / 交付流水线执行，本页不触发真实发布。"
                color: HyDesignerPageTheme.textPrimary
                font.family: HyDesignerPageTheme.bodyFont
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyDesignerPageTheme.spacingMd

            // ── 左：部署目标 ────────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 340
                Layout.fillHeight: true
                radius: HyDesignerPageTheme.radiusLg
                color: HyDesignerPageTheme.panelLight
                border.color: HyDesignerPageTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyDesignerPageTheme.spacingMd
                    spacing: HyDesignerPageTheme.spacingSm

                    Text {
                        text: "部署目标"
                        color: HyDesignerPageTheme.textPrimary
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }
                    Repeater {
                        model: root.targets
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 64
                            radius: HyDesignerPageTheme.radiusSm
                            color: modelData.id === root.selectedTarget ? HyDesignerPageTheme.tableRowHover : HyDesignerPageTheme.bgLight
                            border.color: modelData.id === root.selectedTarget ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Rectangle {
                                    Layout.alignment: Qt.AlignTop
                                    width: 12; height: 12; radius: 6
                                    border.color: modelData.id === root.selectedTarget ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.textSecondary
                                    border.width: 1.5
                                    color: modelData.id === root.selectedTarget ? HyDesignerPageTheme.primaryBlue : "transparent"
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: modelData.name
                                        color: HyDesignerPageTheme.textPrimary
                                        font.family: HyDesignerPageTheme.bodyFont
                                        font.pixelSize: 12
                                        font.bold: true
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.detail
                                        color: HyDesignerPageTheme.textSecondary
                                        font.family: HyDesignerPageTheme.bodyFont
                                        font.pixelSize: 10
                                        wrapMode: Text.WordWrap
                                    }
                                    Text {
                                        visible: !modelData.ready
                                        text: "未就绪：缺少网关凭证（原型演示禁用）"
                                        color: HyDesignerPageTheme.warning
                                        font.family: HyDesignerPageTheme.bodyFont
                                        font.pixelSize: 10
                                    }
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.selectedTarget = modelData.id
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: HyDesignerPageTheme.spacingSm
                        text: "依赖锁（dependencies.lock）"
                        color: HyDesignerPageTheme.textPrimary
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Repeater {
                        model: root.depLock
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 30
                            radius: HyDesignerPageTheme.radiusSm
                            color: HyDesignerPageTheme.bgLight
                            border.color: HyDesignerPageTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.name
                                    color: HyDesignerPageTheme.textPrimary
                                    font.family: HyDesignerPageTheme.bodyFont
                                    font.pixelSize: 11
                                }
                                Text {
                                    text: modelData.version
                                    color: HyDesignerPageTheme.textPrimary
                                    font.family: HyDesignerPageTheme.monoFont
                                    font.pixelSize: 11
                                }
                                Text {
                                    text: modelData.state
                                    color: modelData.state === "locked" ? HyDesignerPageTheme.success : HyDesignerPageTheme.primaryBlue
                                    font.family: HyDesignerPageTheme.bodyFont
                                    font.pixelSize: 10
                                }
                            }
                        }
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            // ── 右：发布参数 ────────────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyDesignerPageTheme.radiusLg
                color: HyDesignerPageTheme.panelLight
                border.color: HyDesignerPageTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyDesignerPageTheme.spacingMd
                    spacing: HyDesignerPageTheme.spacingSm

                    Text {
                        text: "发布参数"
                        color: HyDesignerPageTheme.textPrimary
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Repeater {
                        model: [
                            { key: "version", label: "版本号", hint: "语义化版本；历史 v0.1.0.0 冲突未解前不得复用旧号宣布新成果" },
                            { key: "channel", label: "发布通道", hint: "" },
                            { key: "releaseNotes", label: "发布说明", hint: "" }
                        ]
                        delegate: ColumnLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                text: modelData.label
                                color: HyDesignerPageTheme.textSecondary
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 11
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: modelData.key === "releaseNotes" ? 72 : 30
                                radius: HyDesignerPageTheme.radiusSm
                                color: HyDesignerPageTheme.bgLight
                                border.color: HyDesignerPageTheme.borderLight
                                border.width: 1
                                TextInput {
                                    anchors.fill: parent
                                    anchors.margins: 7
                                    text: root[modelData.key]
                                    color: HyDesignerPageTheme.textPrimary
                                    font.family: modelData.key === "version" ? HyDesignerPageTheme.monoFont : HyDesignerPageTheme.bodyFont
                                    font.pixelSize: 12
                                    selectByMouse: true
                                    wrapMode: modelData.key === "releaseNotes" ? TextInput.Wrap : TextInput.NoWrap
                                    onTextEdited: root[modelData.key] = text
                                }
                            }
                            Text {
                                visible: modelData.hint !== ""
                                Layout.fillWidth: true
                                text: modelData.hint
                                color: HyDesignerPageTheme.textSecondary
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 10
                                wrapMode: Text.WordWrap
                            }
                        }
                    }

                    Text {
                        text: "发布通道"
                        color: HyDesignerPageTheme.textSecondary
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 11
                    }
                    Repeater {
                        model: root.channels
                        delegate: Rectangle {
                            required property var modelData
                            implicitWidth: 72
                            implicitHeight: 26
                            radius: HyDesignerPageTheme.radiusSm
                            color: root.channel === modelData ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.bgLight
                            border.color: root.channel === modelData ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.borderLight
                            border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: modelData
                                color: root.channel === modelData ? HyDesignerPageTheme.onAccentText : HyDesignerPageTheme.textPrimary
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 11
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.channel = modelData
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.topMargin: HyDesignerPageTheme.spacingSm
                        implicitHeight: summaryRow.implicitHeight + 16
                        radius: HyDesignerPageTheme.radiusMd
                        color: HyDesignerPageTheme.bgLight
                        border.color: root.canRelease() ? HyDesignerPageTheme.success : HyDesignerPageTheme.warning
                        border.width: 1
                        ColumnLayout {
                            id: summaryRow
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 2
                            Text {
                                text: "配置摘要"
                                color: HyDesignerPageTheme.textSecondary
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 10
                            }
                            Text {
                                Layout.fillWidth: true
                                text: "目标 " + (root.selectedTargetObj() ? root.selectedTargetObj().name : "—")
                                      + " · 版本 " + root.version + " · 通道 " + root.channel
                                      + (root.canRelease() ? " · 可发起发布" : " · 暂不可发起（目标未就绪或版本为空）")
                                color: HyDesignerPageTheme.textPrimary
                                font.family: HyDesignerPageTheme.monoFont
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
}
