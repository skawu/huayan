pragma ComponentBehavior: Bound

// historyTrend 历史策略与趋势编辑器（#1177 第一阶段：目的建设页面）
// 职责：配置采样、历史保留和趋势展示要求（IA 基线任务）。
// 交互：采样/保留策略表单 + 趋势定义列表（增删选择）+ 选中趋势的 Canvas 预览。
import QtQuick
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root
    color: HyDesignerPageTheme.bgLight

    // 采样与保留策略（mock）
    property int sampleInterval: 1000
    property double deadband: 0.01
    property int retentionDays: 90
    property string aggregation: "1m 平均"

    readonly property var aggregations: ["原始", "1m 平均", "5m 平均", "1h 平均"]

    property var trends: [
        { id: "tr-1", name: "泵前压力趋势", tag: "pressure", range: "最近 1 小时", agg: "1m 平均", color: HyDesignerPageTheme.primaryBlue },
        { id: "tr-2", name: "罐液位趋势", tag: "tank_level", range: "最近 24 小时", agg: "5m 平均", color: HyDesignerPageTheme.success },
        { id: "tr-3", name: "电机状态趋势", tag: "motor_status", range: "最近 7 天", agg: "1h 平均", color: HyDesignerPageTheme.warning }
    ]
    property string selectedId: "tr-1"
    // #1177 U4 边界：趋势预览只在全局「模拟预览」模式下绘制 mock 序列；
    // REAL 模式下趋势数据由历史服务/RTDB 提供，原型不绘制模拟序列（与 preview 一致）。
    property bool simulationPreviewEnabled: true

    function selectedTrend() {
        for (let i = 0; i < trends.length; ++i) if (trends[i].id === selectedId) return trends[i]
        return null
    }
    // 确定性 mock 序列（非随机：原型可重现）
    function seriesPoints(tag) {
        const pts = []
        let v = 1.2
        for (let i = 0; i < 60; ++i) {
            v += Math.sin(i * 0.4) * 0.03 + (i % 7 === 0 ? 0.05 : -0.01)
            pts.push(Math.max(0.2, Math.min(2.0, v)))
        }
        return pts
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
                    text: "historyTrend · 历史策略与趋势编辑器"
                    color: HyDesignerPageTheme.textPrimary
                    font.family: HyDesignerPageTheme.headingFont
                    font.pixelSize: 18
                    font.bold: true
                }
                Text {
                    text: "配置采样、历史保留和趋势展示要求；采样执行与历史存储在运行态，本页只定义策略。"
                    color: HyDesignerPageTheme.textSecondary
                    font.family: HyDesignerPageTheme.bodyFont
                    font.pixelSize: 12
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyDesignerPageTheme.spacingMd

            // ── 左：采样与保留策略 ──────────────────────────────────────
            Rectangle {
                Layout.preferredWidth: 320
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
                        text: "采样与保留"
                        color: HyDesignerPageTheme.textPrimary
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Repeater {
                        model: [
                            { key: "sampleInterval", label: "采样间隔", unit: "ms", numeric: true },
                            { key: "deadband", label: "死区", unit: "工程单位", numeric: true },
                            { key: "retentionDays", label: "保留时长", unit: "天", numeric: true }
                        ]
                        delegate: ColumnLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                text: modelData.label + "（" + modelData.unit + "）"
                                color: HyDesignerPageTheme.textSecondary
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 11
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 30
                                radius: HyDesignerPageTheme.radiusSm
                                color: HyDesignerPageTheme.bgLight
                                border.color: HyDesignerPageTheme.borderLight
                                border.width: 1
                                TextInput {
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    text: String(root[modelData.key])
                                    color: HyDesignerPageTheme.textPrimary
                                    font.family: HyDesignerPageTheme.monoFont
                                    font.pixelSize: 12
                                    selectByMouse: true
                                    onTextEdited: {
                                        const v = modelData.numeric ? parseFloat(text) : text
                                        const patch = {}
                                        patch[modelData.key] = isNaN(v) ? root[modelData.key] : v
                                        root[modelData.key] = patch[modelData.key]
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        Layout.topMargin: HyDesignerPageTheme.spacingSm
                        text: "聚合粒度"
                        color: HyDesignerPageTheme.textSecondary
                        font.family: HyDesignerPageTheme.bodyFont
                        font.pixelSize: 11
                    }
                    Repeater {
                        model: root.aggregations
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 28
                            radius: HyDesignerPageTheme.radiusSm
                            color: root.aggregation === modelData ? HyDesignerPageTheme.tableRowHover : HyDesignerPageTheme.bgLight
                            border.color: root.aggregation === modelData ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.borderLight
                            border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: modelData
                                color: HyDesignerPageTheme.textPrimary
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.aggregation = modelData
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.topMargin: HyDesignerPageTheme.spacingSm
                        implicitHeight: hintRow.implicitHeight + 16
                        radius: HyDesignerPageTheme.radiusMd
                        color: HyDesignerPageTheme.bgLight
                        border.color: HyDesignerPageTheme.borderLight
                        border.width: 1
                        ColumnLayout {
                            id: hintRow
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 2
                            Text {
                                text: "策略摘要"
                                color: HyDesignerPageTheme.textSecondary
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 10
                            }
                            Text {
                                Layout.fillWidth: true
                                text: "每 " + root.sampleInterval + "ms 采样（死区 " + root.deadband
                                      + "），保留 " + root.retentionDays + " 天，聚合 " + root.aggregation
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

            // ── 右：趋势定义 + 预览 ─────────────────────────────────────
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

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: "趋势定义（" + root.trends.length + "）"
                            color: HyDesignerPageTheme.textPrimary
                            font.family: HyDesignerPageTheme.bodyFont
                            font.pixelSize: 13
                            font.bold: true
                        }
                        Rectangle {
                            implicitWidth: 56
                            implicitHeight: 26
                            radius: HyDesignerPageTheme.radiusSm
                            color: HyDesignerPageTheme.primaryBlue
                            Text {
                                anchors.centerIn: parent
                                text: "新增"
                                color: HyDesignerPageTheme.onAccentText
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    const n = root.trends.length + 1
                                    const t = { id: "tr-" + n, name: "新趋势 " + n, tag: "pressure",
                                                range: "最近 1 小时", agg: "原始", color: HyDesignerPageTheme.warning }
                                    root.trends = root.trends.concat([t])
                                    root.selectedId = t.id
                                }
                            }
                        }
                    }

                    Repeater {
                        model: root.trends
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 40
                            radius: HyDesignerPageTheme.radiusSm
                            color: modelData.id === root.selectedId ? HyDesignerPageTheme.tableRowHover : HyDesignerPageTheme.bgLight
                            border.color: modelData.id === root.selectedId ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.borderLight
                            border.width: 1
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                Rectangle {
                                    Layout.alignment: Qt.AlignVCenter
                                    width: 10; height: 10; radius: 5
                                    color: modelData.color
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.name
                                    color: HyDesignerPageTheme.textPrimary
                                    font.family: HyDesignerPageTheme.bodyFont
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: modelData.tag + " · " + modelData.range + " · " + modelData.agg
                                    color: HyDesignerPageTheme.textSecondary
                                    font.family: HyDesignerPageTheme.monoFont
                                    font.pixelSize: 10
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: "删除"
                                    color: HyDesignerPageTheme.dangerRed
                                    font.family: HyDesignerPageTheme.bodyFont
                                    font.pixelSize: 11
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            const next = []
                                            for (let i = 0; i < root.trends.length; ++i)
                                                if (root.trends[i].id !== modelData.id) next.push(root.trends[i])
                                            root.trends = next
                                            if (root.selectedId === modelData.id)
                                                root.selectedId = next.length > 0 ? next[0].id : ""
                                        }
                                    }
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.selectedId = modelData.id
                            }
                        }
                    }

                    // 趋势预览（Canvas 折线，确定性 mock 序列）
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.topMargin: HyDesignerPageTheme.spacingSm
                        radius: HyDesignerPageTheme.radiusMd
                        color: HyDesignerPageTheme.bgLight
                        border.color: HyDesignerPageTheme.borderLight
                        border.width: 1
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 6
                            Text {
                                text: "预览 · " + (root.selectedTrend() ? root.selectedTrend().name : "未选择")
                                color: HyDesignerPageTheme.textPrimary
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 12
                                font.bold: true
                            }
                            Canvas {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                visible: root.simulationPreviewEnabled
                                property var trend: root.selectedTrend()
                                property var points: trend ? root.seriesPoints(trend.tag) : []
                                onPaint: {
                                    const ctx = getContext("2d")
                                    const w = width, h = height
                                    ctx.clearRect(0, 0, w, h)
                                    if (points.length === 0) return
                                    // 网格
                                    ctx.strokeStyle = HyDesignerPageTheme.borderLight
                                    ctx.lineWidth = 1
                                    for (let g = 1; g < 4; ++g) {
                                        const y = (h / 4) * g
                                        ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke()
                                    }
                                    // 折线
                                    ctx.strokeStyle = trend ? trend.color : HyDesignerPageTheme.primaryBlue
                                    ctx.lineWidth = 2
                                    ctx.beginPath()
                                    for (let i = 0; i < points.length; ++i) {
                                        const x = (i / (points.length - 1)) * w
                                        const y = h - ((points[i] - 0.2) / 1.8) * h
                                        if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y)
                                    }
                                    ctx.stroke()
                                }
                                Connections {
                                    target: root
                                    function onSelectedIdChanged() { parent.requestPaint() }
                                }
                            }
                            Text {
                                text: "确定性演示序列（非随机，保证可重现）；真实趋势数据来自历史服务。"
                                color: HyDesignerPageTheme.textSecondary
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 10
                            }
                            Text {
                                Layout.fillWidth: true
                                visible: !root.simulationPreviewEnabled
                                text: "真实接入模式：趋势数据由历史服务 / RTDB 提供，原型不绘制模拟序列。"
                                color: HyDesignerPageTheme.dangerRed
                                font.family: HyDesignerPageTheme.bodyFont
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }
        }
    }
}
