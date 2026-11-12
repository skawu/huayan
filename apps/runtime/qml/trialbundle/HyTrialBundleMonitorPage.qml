import QtQuick 2.15
import QtQuick.Controls 2.15

// S0 Trial Bundle monitor surface (#2917 / #2908). Consumes the wired
// `s0TrialBundle` context property (S0TrialBundleBridge, fed by the runtime
// controlled projection) so a non-implementation target user truthfully
// monitors the approved reference pump (running / fault / pressure / flow),
// with no repo / source / hidden-JSON repair.
//
// 路线图 #2908 步骤②——状态/异常语义清晰可解释：
//   · 连接 connectivity / 新鲜度 freshness / 数据质量 sample-quality 三轴分开标注，不混淆；
//   · 断连时显式说明"显示最后已知值、已标记陈旧"，恢复需新样本才刷新；
//   · 数据为模拟（SIMULATED），醒目标记，不冒充真实运行。
Item {
    id: root
    implicitWidth: 540
    implicitHeight: 460

    readonly property bool connected: s0TrialBundle.connected

    ScrollView {
        anchors.fill: parent
        clip: true
        Column {
            width: root.width
            spacing: 10
            padding: 12

            // ── 标题 + 准入 + 模拟标记 ──────────────────────────────
            Row {
                spacing: 8
                Text {
                    text: "S0 参考泵监控"
                    font.bold: true
                    font.pixelSize: 16
                    color: "#e5e7eb"
                    anchors.verticalCenter: parent.verticalCenter
                }
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    radius: 4
                    color: s0TrialBundle.admissible ? "#064e3b" : "#7f1d1d"
                    implicitWidth: admTxt.implicitWidth + 12
                    implicitHeight: 20
                    Text {
                        id: admTxt
                        anchors.centerIn: parent
                        text: s0TrialBundle.admissible ? "已接纳 admitted" : "未接纳 not admitted"
                        color: "#e5e7eb"
                        font.pixelSize: 11
                    }
                }
                // 模拟数据醒目标记（不冒充真实运行）
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    radius: 4
                    color: "#78350f"
                    border.color: "#f59e0b"
                    border.width: 1
                    implicitWidth: simTxt.implicitWidth + 12
                    implicitHeight: 20
                    Text {
                        id: simTxt
                        anchors.centerIn: parent
                        text: "模拟数据 SIMULATED"
                        color: "#fde68a"
                        font.pixelSize: 11
                        font.bold: true
                    }
                }
            }

            // ── 三轴之一：连接 connectivity ─────────────────────────
            Row {
                spacing: 8
                Rectangle {
                    width: 10; height: 10; radius: 5
                    color: root.connected ? "#16a34a" : "#9ca3af"
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "连接 connectivity: " + (root.connected ? "已连接 connected" : "已断连 disconnected")
                    color: "#e5e7eb"
                    font.pixelSize: 13
                }
            }

            // ── 断连横幅：保留最后已知值、标记陈旧、恢复需新样本 ──
            Rectangle {
                visible: !root.connected
                width: parent.width
                color: "#3f3f46"
                radius: 6
                implicitHeight: discTxt.implicitHeight + 16
                Text {
                    id: discTxt
                    anchors.centerIn: parent
                    width: parent.width - 16
                    wrapMode: Text.WordWrap
                    text: "已断连：下方显示最后已知值，均已标记为陈旧（stale）；重新连接后需收到新样本才会刷新为新鲜（good）。断连期间不显示任何编造的实时值。"
                    color: "#fde68a"
                    font.pixelSize: 12
                }
            }

            Rectangle { width: parent.width; height: 1; color: "#3f3f46" }

            // ── 指标列表（含新鲜度 freshness） ──────────────────────
            Text {
                text: "监测指标（tag = 值 · 数据质量 sample-quality + 新鲜度 freshness）"
                color: "#9ca3af"
                font.pixelSize: 12
            }

            Repeater {
                model: s0TrialBundle.metricsView
                delegate: Row {
                    spacing: 8
                    // 数据质量 sample-quality 徽标
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        radius: 3
                        color: modelData.sampleQuality === "good" ? "#0e7490"
                             : (modelData.sampleQuality === "bad" ? "#b91c1c" : "#a16207")
                        implicitWidth: sqTxt.implicitWidth + 10
                        implicitHeight: 18
                        Text {
                            id: sqTxt
                            anchors.centerIn: parent
                            text: "质量 " + (modelData.sampleQuality === "" ? "unknown" : modelData.sampleQuality)
                            color: "white"
                            font.pixelSize: 10
                        }
                    }
                    // 新鲜度 freshness 徽标
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        radius: 3
                        color: modelData.freshness === "good" ? "#16a34a" : "#a16207"
                        implicitWidth: frTxt.implicitWidth + 10
                        implicitHeight: 18
                        Text {
                            id: frTxt
                            anchors.centerIn: parent
                            text: modelData.freshness === "good" ? "新鲜 good" : "陈旧 stale"
                            color: "white"
                            font.pixelSize: 10
                        }
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.tagName + " = " + modelData.value
                        color: "#e5e7eb"
                        font.pixelSize: 13
                        font.family: "Consolas"
                    }
                }
            }

            // ── 三轴图例：连接 / 新鲜度 / 数据质量 不混淆 ──────────
            Rectangle {
                width: parent.width
                color: "#27272a"
                radius: 6
                implicitHeight: legCol.implicitHeight + 16
                Column {
                    id: legCol
                    anchors.centerIn: parent
                    width: parent.width - 16
                    spacing: 4
                    Text {
                        text: "三轴语义（互不混淆）："
                        color: "#a1a1aa"
                        font.pixelSize: 11
                        font.bold: true
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.WordWrap
                        text: "· 连接 connectivity：Local Runtime 链路是否连通。\n· 新鲜度 freshness：当前值是否是在连接态收到的新样本（good=新鲜；stale=陈旧，即断连期间保留的最后已知值）。\n· 数据质量 sample-quality：最后一次收到样本的质量（good/bad/uncertain/unknown）。非 Good 样本不再被丢弃——其值会显示并标为对应质量，可与新鲜度组合判断（如 新到达但质量差）。"
                        color: "#a1a1aa"
                        font.pixelSize: 11
                    }
                }
            }
        }
    }
}
