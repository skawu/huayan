pragma ComponentBehavior: Bound

// P20 预览与仿真（#1177 第一阶段：目的建设页面）
// 职责：从固定、已验证的工程修订投影启动隔离预览或仿真（IA 基线任务）。
// 交互：修订选择 → 启动/停止预览 → 模拟运行态（tag 值 tick + 质量/新鲜度/连通性指示）
//       → 边界声明：该投影不是生产 RuntimeSnapshot。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgLight

    property var revisions: [
        { id: "rev-3", label: "rev-3 · 2026-10-21 14:20", state: "validated", note: "校验通过（0 错误 2 提示）" },
        { id: "rev-2", label: "rev-2 · 2026-10-20 09:11", state: "validated", note: "校验通过（0 错误 0 提示）" },
        { id: "rev-1", label: "rev-1 · 2026-10-18 16:02", state: "rejected", note: "校验未通过（1 阻塞：引用缺失）" }
    ]
    property string selectedRevision: "rev-3"
    property bool running: false
    property var liveValues: ({ "pressure": 1.20, "motor_status": 1, "tank_level": 0.55 })
    property int tickCount: 0
    // #1177 U4 边界：P20 的隔离模拟预览只在全局「模拟预览」模式下可用；
    // 若全局为真实接入（REAL），预览不可用——它不连接现场设备 / RTDB，不得冒充真实运行。
    property bool simulationPreviewEnabled: true

    readonly property var tagMeta: [
        { tag: "pressure", label: "泵前压力", unit: "MPa", min: 1.0, max: 2.0 },
        { tag: "motor_status", label: "电机状态", unit: "", min: 0, max: 1 },
        { tag: "tank_level", label: "罐液位", unit: "%", min: 0.2, max: 0.9 }
    ]

    function selectedRev() {
        for (let i = 0; i < revisions.length; ++i)
            if (revisions[i].id === selectedRevision) return revisions[i]
        return null
    }

    Timer {
        id: simTimer
        interval: 800
        repeat: true
        onTriggered: {
            root.tickCount += 1
            const t = root.tickCount
            const next = {
                "pressure": 1.2 + Math.sin(t * 0.5) * 0.25 + (t % 9 === 0 ? 0.3 : 0),
                "motor_status": (t % 17 === 0) ? 0 : 1,
                "tank_level": 0.55 + Math.cos(t * 0.3) * 0.15
            }
            root.liveValues = next
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage + 6
        spacing: HyPrototypeTheme.spacingMd

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    text: "P20 · 预览与仿真"
                    color: HyPrototypeTheme.textPrimary
                    font.family: HyPrototypeTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "从固定、已验证的工程修订投影启动隔离预览或仿真；该投影不是生产 RuntimeSnapshot。"
                    color: HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }
            Rectangle {
                implicitWidth: runStateText.implicitWidth + 20
                implicitHeight: 24
                radius: HyPrototypeTheme.radiusMd
                color: HyPrototypeTheme.bgLight
                border.color: root.running ? HyPrototypeTheme.success : HyPrototypeTheme.borderLight
                border.width: 1
                Text {
                    id: runStateText
                    anchors.centerIn: parent
                    text: root.running ? "运行中" : "已停止"
                    color: root.running ? HyPrototypeTheme.success : HyPrototypeTheme.textSecondary
                    font.family: HyPrototypeTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: HyPrototypeTheme.spacingMd

            // ── 修订选择 ────────────────────────────────────────────────
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyPrototypeTheme.radiusLg
                color: HyPrototypeTheme.panelLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.spacingMd
                    spacing: HyPrototypeTheme.spacingSm

                    Text {
                        text: "工程修订投影"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Repeater {
                        model: root.revisions
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 48
                            radius: HyPrototypeTheme.radiusSm
                            color: modelData.id === root.selectedRevision ? HyPrototypeTheme.tableRowHover : HyPrototypeTheme.bgLight
                            border.color: modelData.id === root.selectedRevision ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.borderLight
                            border.width: 1
                            opacity: modelData.state === "rejected" ? 0.55 : 1.0
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Rectangle {
                                    Layout.alignment: Qt.AlignVCenter
                                    width: 10; height: 10; radius: 5
                                    color: modelData.state === "validated" ? HyPrototypeTheme.success : HyPrototypeTheme.dangerRed
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text {
                                        text: modelData.label
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.monoFont
                                        font.pixelSize: 11
                                    }
                                    Text {
                                        text: modelData.note
                                        color: HyPrototypeTheme.textSecondary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 10
                                    }
                                }
                                Text {
                                    visible: modelData.state === "rejected"
                                    text: "不可用于预览"
                                    color: HyPrototypeTheme.dangerRed
                                    font.family: HyPrototypeTheme.bodyFont
                                    font.pixelSize: 10
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: modelData.state === "validated"
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: root.selectedRevision = modelData.id
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Rectangle {
                            implicitWidth: startBtnText.implicitWidth + 24
                            implicitHeight: 32
                            radius: HyPrototypeTheme.radiusSm
                            color: (!root.simulationPreviewEnabled || root.running || !root.selectedRev() || root.selectedRev().state !== "validated")
                                ? HyPrototypeTheme.borderLight : HyPrototypeTheme.primaryBlue
                            Text {
                                id: startBtnText
                                anchors.centerIn: parent
                                text: root.simulationPreviewEnabled ? "启动预览" : "模拟预览已禁用"
                                color: HyPrototypeTheme.onAccentText
                                font.family: HyPrototypeTheme.bodyFont
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: root.simulationPreviewEnabled && !root.running && !!root.selectedRev() && root.selectedRev().state === "validated"
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: {
                                    root.running = true
                                    root.tickCount = 0
                                    simTimer.start()
                                }
                            }
                        }
                        Rectangle {
                            implicitWidth: stopBtnText.implicitWidth + 24
                            implicitHeight: 32
                            radius: HyPrototypeTheme.radiusSm
                            color: HyPrototypeTheme.bgLight
                            border.color: HyPrototypeTheme.dangerRed
                            border.width: 1
                            Text {
                                id: stopBtnText
                                anchors.centerIn: parent
                                text: "停止"
                                color: HyPrototypeTheme.dangerRed
                                font.family: HyPrototypeTheme.bodyFont
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: root.running
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: { root.running = false; simTimer.stop() }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 46
                        radius: HyPrototypeTheme.radiusMd
                        color: HyPrototypeTheme.bgLight
                        border.color: HyPrototypeTheme.warning
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: "边界声明：预览/仿真在隔离投影中进行，使用模拟数据；它不连接现场设备，也不是生产 RuntimeSnapshot/RuntimePackage。"
                            color: HyPrototypeTheme.textPrimary
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 52
                        radius: HyPrototypeTheme.radiusMd
                        visible: !root.simulationPreviewEnabled
                        color: HyPrototypeTheme.bgLight
                        border.color: HyPrototypeTheme.dangerRed
                        border.width: 1
                        Text {
                            anchors.fill: parent
                            anchors.margins: 8
                            text: "当前为真实接入模式（REAL）：模拟预览不可用——它不连接现场设备 / RTDB。演示请保持「模拟预览」开启；发布时以真实 Tag/RTDB 适配器替换模拟数据源即完成真实接入。"
                            color: HyPrototypeTheme.textPrimary
                            font.family: HyPrototypeTheme.bodyFont
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }

            // ── 模拟运行态 ──────────────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 460
                Layout.fillHeight: true
                radius: HyPrototypeTheme.radiusLg
                color: HyPrototypeTheme.panelLight
                border.color: HyPrototypeTheme.borderLight
                border.width: 1
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.spacingMd
                    spacing: HyPrototypeTheme.spacingSm

                    Text {
                        text: "模拟运行态（隔离）"
                        color: HyPrototypeTheme.textPrimary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Repeater {
                        model: root.tagMeta
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 56
                            radius: HyPrototypeTheme.radiusSm
                            color: HyPrototypeTheme.bgLight
                            border.color: HyPrototypeTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 10
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        text: modelData.label + "（" + modelData.tag + "）"
                                        color: HyPrototypeTheme.textSecondary
                                        font.family: HyPrototypeTheme.bodyFont
                                        font.pixelSize: 10
                                    }
                                    Text {
                                        text: root.running
                                            ? (modelData.tag === "motor_status"
                                                ? (root.liveValues["motor_status"] === 1 ? "运行" : "停止")
                                                : root.liveValues[modelData.tag].toFixed(2) + " " + modelData.unit)
                                            : "—"
                                        color: HyPrototypeTheme.textPrimary
                                        font.family: HyPrototypeTheme.monoFont
                                        font.pixelSize: 16
                                        font.bold: true
                                    }
                                }
                                ColumnLayout {
                                    Layout.alignment: Qt.AlignVCenter
                                    spacing: 3
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: root.running ? HyPrototypeTheme.success : HyPrototypeTheme.textSecondary
                                        }
                                        Text {
                                            text: root.running ? "good" : "unknown"
                                            color: HyPrototypeTheme.textSecondary
                                            font.family: HyPrototypeTheme.monoFont
                                            font.pixelSize: 10
                                        }
                                    }
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: root.running ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.textSecondary
                                        }
                                        Text {
                                            text: root.running ? "fresh" : "never-observed"
                                            color: HyPrototypeTheme.textSecondary
                                            font.family: HyPrototypeTheme.monoFont
                                            font.pixelSize: 10
                                        }
                                    }
                                    RowLayout {
                                        spacing: 4
                                        Rectangle {
                                            width: 8; height: 8; radius: 4
                                            color: HyPrototypeTheme.primaryBlueDark
                                        }
                                        Text {
                                            text: "connected(sim)"
                                            color: HyPrototypeTheme.textSecondary
                                            font.family: HyPrototypeTheme.monoFont
                                            font.pixelSize: 10
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }
                    Text {
                        Layout.fillWidth: true
                        text: root.running
                            ? "已接收 " + root.tickCount + " 个模拟样本；数据质量随模拟值变化（电机停止样本呈现非 good 时如实呈现）。"
                            : "选择已验证修订并启动预览；样本仅在预览运行期间产生。"
                        color: HyPrototypeTheme.textSecondary
                        font.family: HyPrototypeTheme.bodyFont
                        font.pixelSize: 10
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}
